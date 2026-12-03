#include "../classes/FlowAIManager.hpp"
#include "../classes/FlowAIPathnode.hpp"
#include "../classes/FlowAILayer.hpp"

#include <unordered_set>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/resource_saver.hpp>
#include <godot_cpp/classes/label3d.hpp>

const Color DEBUG_GRID_LINE_COLOR = Color(0.0f, 1.0f, 0.0f, 0.5f);

namespace FlowAI {
	FlowAIManager* FlowAIManager::singleton = nullptr;

	HashMap<Vector2i, FlowAISector> g_sectors_database;
	std::vector<FlowAILayer*> g_layers_database;

	FlowAIManager::FlowAIManager() { if (singleton == nullptr) singleton = this; };
	FlowAIManager::~FlowAIManager() { if (singleton == this) singleton = nullptr; };

	void FlowAIManager::_bind_methods() {
		ClassDB::bind_method(D_METHOD("set_section_size"), &FlowAIManager::set_section_size);
		ClassDB::bind_method(D_METHOD("set_section_rows"), &FlowAIManager::set_section_rows);
		ClassDB::bind_method(D_METHOD("set_section_cols"), &FlowAIManager::set_section_cols);
		ClassDB::bind_method(D_METHOD("set_draw_debug"), &FlowAIManager::set_draw_debug);

		ClassDB::bind_method(D_METHOD("get_section_size"), &FlowAIManager::get_section_size);
		ClassDB::bind_method(D_METHOD("get_section_rows"), &FlowAIManager::get_section_rows);
		ClassDB::bind_method(D_METHOD("get_section_cols"), &FlowAIManager::get_section_cols);
		ClassDB::bind_method(D_METHOD("get_draw_debug"), &FlowAIManager::get_draw_debug);

		ADD_PROPERTY(PropertyInfo(Variant::BOOL, "draw_debug"), "set_draw_debug", "get_draw_debug");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "section_size"), "set_section_size", "get_section_size");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "section_rows"), "set_section_rows", "get_section_rows");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "section_cols"), "set_section_cols", "get_section_cols");
	}

	void FlowAIManager::_notification(int p_what) {
		switch (p_what) {
			// ENTER TREE
			case NOTIFICATION_ENTER_TREE:
				set_process(true);
			
				// Section Grid Preview
				grid_preview = memnew(MeshInstance3D);
				imm_grid_mesh.instantiate();
				grid_preview->set_mesh(imm_grid_mesh);
				add_child(grid_preview);

				// Pathnode Connections Preview
				pathnode_connections_preview = memnew(MeshInstance3D);
				imm_pathnode_connections_mesh.instantiate();
				pathnode_connections_preview->set_mesh(imm_pathnode_connections_mesh);
				add_child(pathnode_connections_preview);

				if (!Engine::get_singleton()->is_editor_hint()) { // RUNTIME
					bake_sections();
					_setup_macro_astar();
				}
				break;

			// PROCESS
			case NOTIFICATION_PROCESS:
				// Debug only in Editor Mode
				if (get_draw_debug()) {
					_draw_section_debug(0.5f);
					_draw_pathnode_links();
				}
				break;
			case NOTIFICATION_EXIT_TREE:
				if (grid_preview) grid_preview->queue_free();
				if (pathnode_connections_preview) pathnode_connections_preview->queue_free();
				break;
		}
	}


	/////////////////////////////////////////////////////////////////////////////
	// EDITOR
	/////////////////////////////////////////////////////////////////////////////
	void FlowAIManager::bake_sections() {
		const int half_cols = section_cols / 2;
		const int half_rows = section_rows / 2;
		unsigned int section_id_counter = 0;
		int nodes_baked = 0;
		int nodes_out_of_bounds = 0;

		// Start clean so a re-bake never keeps stale sectors or layers
		g_sectors_database.clear();
		g_layers_database.clear();

		std::vector<FlowAIPathnode*> _pathnodes = get_pathnode_list();

		// Pre-create empty sectors within the grid limits
		for (int r = -half_rows; r < half_rows; ++r) {
			for (int c = -half_cols; c < half_cols; ++c) {
				FlowAISector new_sector;
				new_sector.id = section_id_counter++;
				new_sector.center_position = Vector3(
					c * section_size + (section_size / 2.0f),
					0.0f,
					r * section_size + (section_size / 2.0f)
				);
				g_sectors_database[Vector2i(c, r)] = new_sector;
			}
		}

		// Assign each pathnode to its sector and collect the layers in use
		for (FlowAIPathnode* pathnode : _pathnodes) {
			if (!pathnode) continue;

			Vector2i node_sector = _get_section_coords(pathnode->get_global_position());
			if (!_is_within_grid_bounds(node_sector)) {
				nodes_out_of_bounds++;
				continue;
			}

			FlowAISector& sector = g_sectors_database[node_sector];
			sector.micro_pathnodes.push_back(pathnode->get_id());
			pathnode->set_sector_id(sector.get_id());
			pathnode->set_sector_coord(node_sector);
			nodes_baked++;

			// Each layer is registered once, through the pathnodes that belong to it
			FlowAILayer* layer = pathnode->get_layer_onwer();
			if (!layer) {
				UtilityFunctions::print("[FlowAI] Pathnode without layer owner: ", pathnode->get_name());
				continue;
			}
			if (std::find(g_layers_database.begin(), g_layers_database.end(), layer) == g_layers_database.end()) {
				g_layers_database.push_back(layer);
			}
		}

		UtilityFunctions::print("[FlowAI] Bake complete! Nodes baked: ", nodes_baked, " | Out of bounds: ", nodes_out_of_bounds, " | Layers: ", (int)g_layers_database.size());
	}

	void FlowAIManager::create_layer() {
		FlowAILayer* new_layer = memnew(FlowAILayer);
		Node* scene_root = get_tree() ? get_tree()->get_edited_scene_root() : nullptr;

		new_layer->set_name("FlowAILayer");

		add_child(new_layer);
		if (scene_root) new_layer->set_owner(scene_root);
		else new_layer->set_owner(this);

		if (Engine::get_singleton()->is_editor_hint()) {
			if (EditorInterface* editor = EditorInterface::get_singleton()) {
				editor->edit_node(new_layer);
			}
		}

		UtilityFunctions::print("[FlowAI] Added new layer");
	}

	void FlowAIManager::connect_pathnodes(FlowAIPathnode* _fromNode, FlowAIPathnode* _toNode) {
		if (_fromNode && _toNode) {
			PackedInt32Array link_data = _fromNode->get_links_id();
			UtilityFunctions::print("Before: ", link_data);
			if (!link_data.has(_toNode->get_id())) {
				link_data.push_back(_toNode->get_id());
				_fromNode->set_links(link_data);
				UtilityFunctions::print("[FlowAI] Pathnodes '", _fromNode->get_name(), "' and '", _toNode->get_name(), " were connected!");
				UtilityFunctions::print("After: ", link_data);
			}
		}
	}

	void FlowAIManager::disconnect_pathnodes(FlowAIPathnode* _fromNode, FlowAIPathnode* _toNode) {
		if (_fromNode && _toNode) {
			PackedInt32Array link_data = _fromNode->get_links_id();
			if (link_data.has(_toNode->get_id())) {
				link_data.erase(_toNode->get_id());
				_fromNode->set_links(link_data);
				UtilityFunctions::print("[FlowAI] Pathnodes '", _fromNode->get_name(), "' and '", _toNode->get_name(), " were disconnected!");
			}
		}
	}

	/////////////////////////////////////////////////////////////////////////////
	// CALLS
	/////////////////////////////////////////////////////////////////////////////
	
	// Setup micro (sections) and macro (pathnode) AStar3D.
	void FlowAIManager::_setup_macro_astar() {
		// this function is used after _reload_data_from_bake_data() function because 
		// of the sections and pathnodes database.

		astar_macro = memnew(AStar3D);

		for (const auto &E : g_sectors_database) {
			Vector2i coord = E.key;
			FlowAISector sector_ref = E.value;
			astar_macro->add_point(sector_ref.get_id(), sector_ref.get_center_position());
		}

		// Connect neighbor sections based on micro (pathnodes connections)
		for (const auto& layer : g_layers_database) {
			for (const auto& current_node : layer->get_pathnode_list()) {
				if (!current_node) continue;

				unsigned int current_sector_id = current_node->get_sector_id();
				PackedInt32Array linked_ids = current_node->get_links_id();

				for (int j = 0; j < linked_ids.size(); ++j) {
					uint32_t target_node_id = linked_ids[j];

					FlowAIPathnode* target_node = layer->get_pathnode(target_node_id);
					if (target_node) {
						unsigned int target_sector_id = target_node->get_sector_id();
						if (current_sector_id != target_sector_id) {
							astar_macro->connect_points(current_sector_id, target_sector_id, true);
							//UtilityFunctions::print("[FlowAI] AStar Macro Points: ", current_sector_id, ", and ", target_sector_id, " has Connected");
						}
					}
				}
			}
		}

		UtilityFunctions::print("[FlowAI] Macro Graph generated and neighbors connected.");
	}

	void FlowAIManager::set_draw_debug(bool _value) { 
		m_draw_debug = _value; 
		if (pathnode_connections_preview) pathnode_connections_preview->set_visible(_value);
		if (grid_preview) grid_preview->set_visible(_value);

		for (auto& child : get_pathnode_list()) {
			child->set_pathnode_debug(_value);
		}
	};

	std::unordered_map<unsigned int, FlowAISector> FlowAIManager::get_sectors_list() {
		std::unordered_map<unsigned int, FlowAISector> list;
		for (auto &E : g_sectors_database) {
			// It Only return sectors that have pathnodes!
			// Maybe i can change it one day.
			// I dit it because in get_random_path, its more functional get only the sections that have pathnodes.
			if (E.value.micro_pathnodes.size() > 0) list[E.value.get_id()] = E.value;
		}
		return list;
	}

	// Works in editor and runtime
	// Dont get pathnodes that are disabled
	std::vector<FlowAILayer*> FlowAIManager::get_layers_list() {
		TypedArray<Node> my_children = get_children();
		std::vector<FlowAILayer*> arr_layer_list;
		g_layers_database.clear();

		for (int i = 0; i < my_children.size(); i++) {
			FlowAILayer* layer = Object::cast_to<FlowAILayer>(my_children[i]);
			if (layer) { arr_layer_list.push_back(layer); }
		}
		return arr_layer_list;
	}

	// Get all pathnodes from all layers.
	std::vector<FlowAIPathnode*> FlowAIManager::get_pathnode_list() {
		std::vector<FlowAIPathnode*> _pathnodes;
		for (const auto& layer : get_layers_list()) {
			for (const auto& pathnode : layer->get_pathnode_list()) {
				_pathnodes.push_back(pathnode);
			}
		}
		return _pathnodes;
	}

	HashMap<uint32_t, FlowAIPathnode*> FlowAIManager::get_pathnode_ids_map() {
		HashMap<uint32_t, FlowAIPathnode*> map;
		const std::vector<FlowAIPathnode*> pathnodes = get_pathnode_list();

		map.reserve(pathnodes.size());
		for (FlowAIPathnode* node : pathnodes) {
			if (node) map[node->get_id()] = node;
		}

		return map;
	}

	HashMap<String, FlowAIPathnode*> FlowAIManager::get_pathnode_names_map() {
		HashMap<String, FlowAIPathnode*> map;
		const std::vector<FlowAIPathnode*> pathnodes = get_pathnode_list();

		map.reserve(pathnodes.size());
		for (FlowAIPathnode* node : pathnodes) {
			if (node) map[node->get_name()] = node;
		}

		return map;
	}

	FlowAILayer* FlowAIManager::get_layer_by_name(const StringName& _layer_name) {
		if (_layer_name.is_empty()) {
			return nullptr;
		}

		for (auto& it : get_layers_list()) {
			if (it->get_name() == _layer_name) {
				return it;
			}
		}

		return nullptr;
	}

	// this function can only be used on runtime.
	FlowAISector* FlowAIManager::get_sector_by_coord(Vector2i _coord) const {
		auto it = g_sectors_database.find(_coord);
		if (it != g_sectors_database.end()) {
			return &(it->value);
		}
		return nullptr;
	}

	FlowAISector* FlowAIManager::get_sector_by_id(uint32_t _id) const {
		for (auto& E : g_sectors_database) {
			if (E.value.get_id() == _id) {
				return &(E.value);
			}
		}
		return nullptr;
	}

	// this function can only be used on runtime.
	FlowAISector* FlowAIManager::get_sector_by_pos(Vector3 _pos) const {
		Vector2i coord = _get_section_coords(_pos);
		auto it = g_sectors_database.find(coord);
		if (it != g_sectors_database.end()) {
			return &(it->value);
		}
		return nullptr;
	}

	FlowAISector* FlowAIManager::get_closest_sector_by_pos_that_have_pathnode(Vector3 _pos) const {
		Vector2i start_coord = _get_section_coords(_pos);
		auto it_start = g_sectors_database.find(start_coord);
		if (it_start != g_sectors_database.end()) {
			FlowAISector& current_sector = it_start->value;
			if (!current_sector.micro_pathnodes.empty()) {
				return &current_sector;
			}
		}

		// If the current_sector.micro_pathnode is empty: Get the closest sector that isnt empty!
		FlowAISector* closest_sector = nullptr;
		float min_dist = INFINITY;

		for (auto& E : g_sectors_database) {
			FlowAISector& sector = E.value;
			if (sector.micro_pathnodes.empty()) continue;
			float dist = _pos.distance_to(sector.get_center_position());
			if (dist < min_dist) {
				min_dist = dist;
				closest_sector = &sector;
			}
		}

		return closest_sector;
	}

	// Discover which section the pathnode position is in
	// The origin is always (0.0, 0.0, 0.0).
	Vector2i FlowAIManager::_get_section_coords(Vector3 _global_pos) const {
		int col = Math::floor(_global_pos.x / (float)section_size);
		int row = Math::floor(_global_pos.z / (float)section_size);
		return Vector2i(col, row);
	}

	// Check if pathnode position is in within grid bounds
	bool FlowAIManager::_is_within_grid_bounds(Vector2i p_coords) const {
		int half_cols = section_cols / 2;
		int half_rows = section_cols / 2;
		return (p_coords.x >= -half_cols && p_coords.x < half_cols) &&
			(p_coords.y >= -half_rows && p_coords.y < half_rows);
	}

	/////////////////////////////////////////////////////////////////////////////
	// DEBUG
	/////////////////////////////////////////////////////////////////////////////

	void FlowAIManager::_draw_section_debug(float _height) {
		if (imm_grid_mesh.is_null()) return;

		imm_grid_mesh->clear_surfaces();
		if (section_size <= 0 || section_rows <= 0 || section_cols <= 0) return;

		// Same bounds used by bake_sections(): sectors go from -half to half - 1
		const int half_cols = section_cols / 2;
		const int half_rows = section_rows / 2;

		const float min_x = -half_cols * (float)section_size;
		const float max_x = half_cols * (float)section_size;
		const float min_z = -half_rows * (float)section_size;
		const float max_z = half_rows * (float)section_size;

		Ref<StandardMaterial3D> material;
		material.instantiate();
		material->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
		material->set_albedo(DEBUG_GRID_LINE_COLOR);
		material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);

		imm_grid_mesh->surface_begin(Mesh::PRIMITIVE_LINES, material);

		// Lines running along Z (one per column boundary)
		for (int c = -half_cols; c <= half_cols; ++c) {
			const float x = c * (float)section_size;
			imm_grid_mesh->surface_add_vertex(Vector3(x, _height, min_z));
			imm_grid_mesh->surface_add_vertex(Vector3(x, _height, max_z));
		}

		// Lines running along X (one per row boundary)
		for (int r = -half_rows; r <= half_rows; ++r) {
			const float z = r * (float)section_size;
			imm_grid_mesh->surface_add_vertex(Vector3(min_x, _height, z));
			imm_grid_mesh->surface_add_vertex(Vector3(max_x, _height, z));
		}

		imm_grid_mesh->surface_end();
	}

	void FlowAIManager::_draw_pathnode_links() {
		if (imm_pathnode_connections_mesh.is_null()) return;
		imm_pathnode_connections_mesh->clear_surfaces();

		const std::vector<FlowAIPathnode*> pathnodes = get_pathnode_list();
		HashMap<String, FlowAIPathnode*> pathnode_map = get_pathnode_names_map();

		const Vector3 lift(0.0f, 0.25f, 0.0f); // avoids z-fighting with the ground

		PackedVector3Array points;
		PackedColorArray colors;

		for (FlowAIPathnode* origin : pathnodes) {
			if (!origin) break;

			const uint32_t origin_id = origin->get_id();
			const bool two_way = origin->is_bidirectional();

			for (auto link_id : origin->get_links_name()) {
				auto target_it = pathnode_map.find((String)link_id);
				if (target_it == pathnode_map.end()) continue;

				FlowAIPathnode* target = target_it->value;

				points.push_back(origin->get_global_position() + lift);
				points.push_back(target->get_global_position() + lift);
				colors.push_back(origin->get_layer_onwer()->get_layer_color());
				colors.push_back(origin->get_layer_onwer()->get_layer_color());
			}
		}

		if (points.is_empty()) return;

		Ref<StandardMaterial3D> line_material;
		line_material.instantiate();
		line_material->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
		line_material->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);

		imm_pathnode_connections_mesh->surface_begin(Mesh::PRIMITIVE_LINES, line_material);
		for (int i = 0; i < points.size(); ++i) {
			imm_pathnode_connections_mesh->surface_set_color(colors[i]);
			imm_pathnode_connections_mesh->surface_add_vertex(points[i]);
		}
		imm_pathnode_connections_mesh->surface_end();
	}
}