#include "../classes/FlowAIManager.hpp"
#include "../classes/FlowAIPathnode.hpp"
#include "../classes/FlowAILayer.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters3d.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/classes/physics_direct_space_state3d.hpp>
#include <godot_cpp/classes/box_mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/project_settings.hpp>

#include <unordered_set>

using namespace godot;

namespace FlowAI {
	FlowAIPathnode::FlowAIPathnode() {};
	FlowAIPathnode::~FlowAIPathnode() {};

	void FlowAIPathnode::_bind_methods() {
		ClassDB::bind_method(D_METHOD("set_id"), &FlowAIPathnode::set_id);
		ClassDB::bind_method(D_METHOD("set_prev_node_id"), &FlowAIPathnode::set_prev_node_id);
		ClassDB::bind_method(D_METHOD("set_links"), &FlowAIPathnode::set_links);
		ClassDB::bind_method(D_METHOD("set_sector_id", "_value"), &FlowAIPathnode::set_sector_id);
		ClassDB::bind_method(D_METHOD("set_sector_coord", "_value"), &FlowAIPathnode::set_sector_coord);
		ClassDB::bind_method(D_METHOD("set_disabled", "_value"), &FlowAIPathnode::set_disabled);
		ClassDB::bind_method(D_METHOD("set_bidirectional", "_value"), &FlowAIPathnode::set_bidirectional);
		ClassDB::bind_method(D_METHOD("set_weight_scale", "_value"), &FlowAIPathnode::set_weight_scale);

		ClassDB::bind_method(D_METHOD("get_id"), &FlowAIPathnode::get_id);
		ClassDB::bind_method(D_METHOD("get_prev_node_id"), &FlowAIPathnode::get_prev_node_id);
		ClassDB::bind_method(D_METHOD("get_links_id"), &FlowAIPathnode::get_links_id);
		ClassDB::bind_method(D_METHOD("get_links_name"), &FlowAIPathnode::get_links_name);
		ClassDB::bind_method(D_METHOD("get_links"), &FlowAIPathnode::get_links);
		ClassDB::bind_method(D_METHOD("get_sector_id"), &FlowAIPathnode::get_sector_id);
		ClassDB::bind_method(D_METHOD("get_sector_coord"), &FlowAIPathnode::get_sector_coord);
		ClassDB::bind_method(D_METHOD("is_disabled"), &FlowAIPathnode::is_disabled);
		ClassDB::bind_method(D_METHOD("is_bidirectional"), &FlowAIPathnode::is_bidirectional);
		ClassDB::bind_method(D_METHOD("get_weight_scale"), &FlowAIPathnode::get_weight_scale);

		ClassDB::add_property("FlowAIPathnode", PropertyInfo(Variant::INT, "id", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_STORAGE), "set_id", "get_id");
		ClassDB::add_property("FlowAIPathnode", PropertyInfo(Variant::INT, "prev_pathnode_id", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_STORAGE), "set_prev_node_id", "get_prev_node_id");
		ClassDB::add_property("FlowAIPathnode", PropertyInfo(Variant::INT, "sector_id", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_STORAGE), "set_sector_id", "get_sector_id");
		ClassDB::add_property("FlowAIPathnode", PropertyInfo(Variant::PACKED_INT32_ARRAY, "links", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_STORAGE), "set_links", "get_links");

		ClassDB::add_property("FlowAIPathnode", PropertyInfo(Variant::BOOL, "Pathnode Disabled"), "set_disabled", "is_disabled");
		ClassDB::add_property("FlowAIPathnode", PropertyInfo(Variant::BOOL, "Bi-Directional"), "set_bidirectional", "is_bidirectional");
		ClassDB::add_property("FlowAIPathnode", PropertyInfo(Variant::FLOAT, "Weight Scale"), "set_weight_scale", "get_weight_scale");

		ClassDB::bind_method(D_METHOD("create_next_pathnode"), &FlowAIPathnode::create_next_pathnode);
		ClassDB::bind_method(D_METHOD("snap_to_ground"), &FlowAIPathnode::snap_to_ground);
	}

	// Create debug meshes
	void FlowAIPathnode::_notification(int p_what) {
		switch (p_what) {
			case NOTIFICATION_ENTER_TREE: {
				set_process(true);

				// PATHNODE MESH PREVIEW
				pathnode_mesh_preview = memnew(MeshInstance3D);
				pathnode_name_preview = memnew(Label3D);

				Ref<BoxMesh> box_mesh;
				box_mesh.instantiate();
				box_mesh->set_size(Vector3(0.2f, 0.2f, 0.2f));

				Ref<StandardMaterial3D> material;
				material.instantiate();
				material->set_albedo(Color(0.0f, 0.6f, 1.0f, 0.7f)); // blue neon with 70% of opacity
				material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
				material->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);

				box_mesh->set_material(material);
				pathnode_mesh_preview->set_mesh(box_mesh);


				// PATHNODE NAME PREVIEW
				pathnode_name_preview->set_billboard_mode(BaseMaterial3D::BILLBOARD_FIXED_Y);

				add_child(pathnode_mesh_preview);
				add_child(pathnode_name_preview);

				Vector3 my_pos = get_global_position();
				my_pos.y += 1.0;
				pathnode_name_preview->set_global_position(my_pos);

				update_debug();
				break;
			}

			case NOTIFICATION_EXIT_TREE: {
				for (auto& link_id : get_links_id()) {
					FlowAIPathnode* pathnode_link_ref = get_layer_onwer()->get_pathnode(link_id);
					pathnode_link_ref->set_prev_node_id(-1);
				}

				if (pathnode_mesh_preview) pathnode_mesh_preview->queue_free();
				if (pathnode_name_preview) pathnode_name_preview->queue_free();
				break;
			}

			case NOTIFICATION_PROCESS:
				break;
		}
	}

	// CALLS
	void FlowAIPathnode::create_next_pathnode() {
		if (get_layer_onwer()) {
			get_layer_onwer()->create_pathnode(get_id());
		}
	}

	void FlowAIPathnode::snap_to_ground() {
		Ref<World3D> world = get_world_3d();
		if (world.is_null()) return;
		PhysicsDirectSpaceState3D* space_state = world->get_direct_space_state();
		if (!space_state) return;
		Vector3 start_pos = get_global_position();
		Vector3 end_pos = start_pos + Vector3(0, -100.0f, 0);
		Ref<PhysicsRayQueryParameters3D> query = PhysicsRayQueryParameters3D::create(start_pos, end_pos);
		Dictionary result = space_state->intersect_ray(query);
		if (!result.is_empty()) {
			Vector3 hit_point = result["position"];
			set_global_position(hit_point);
		}
	}

	void FlowAIPathnode::set_pathnode_debug(bool _value) {
		// hide previews if is release build
		if (!is_debug_build()) {
			pathnode_mesh_preview->hide();
			pathnode_name_preview->hide();
			return;
		}

		if (pathnode_mesh_preview) pathnode_mesh_preview->set_visible(_value);
		if (pathnode_name_preview) pathnode_name_preview->set_visible(_value);
	}

	PackedStringArray FlowAIPathnode::get_links_name() {
		PackedStringArray _arr;

		FlowAILayer* layer = get_layer_onwer();
		if (!Object::cast_to<FlowAILayer>(get_parent())) {
			UtilityFunctions::print("[FlowAI::FlowAIPathnode::get_links_name] Parent isn't a FlowAILayer");
			return _arr; 
		}

		std::vector<FlowAIPathnode*> _pathnode_list = layer->get_pathnode_list();
		for (uint32_t n_id : get_links_id()) {
			for (FlowAIPathnode* candidate : _pathnode_list) {
				if (candidate && candidate->get_id() == n_id) {
					_arr.append(candidate->get_name());
					break;
				}
			}
		}

		return _arr;
	}

	PackedInt32Array FlowAIPathnode::get_links_id(bool _sanitize_links) {
		// Sanitize links is used on editor to avoid a pathnode have a link that doenst exists more.
		if (!_sanitize_links) {
			return m_links;
		}

		std::vector<FlowAIPathnode*> pathnodes_list = get_layer_onwer()->get_pathnode_list();
		std::unordered_set<uint32_t> valid_ids;

		valid_ids.reserve(pathnodes_list.size());

		for (FlowAIPathnode* pathnode : pathnodes_list) {
			if (pathnode) {
				valid_ids.insert(pathnode->get_id());
			}
		}

		// Prev pathnode ID
		int32_t prev_id = get_prev_node_id();
		if (prev_id != -1 && valid_ids.count(static_cast<uint32_t>(prev_id)) == 0) {
			set_prev_node_id(-1);
		}

		// Pathnode Links
		PackedInt32Array valid_links;
		for (auto& link_id : m_links) {
			if (link_id >= 0 && valid_ids.count(static_cast<uint32_t>(link_id)) > 0) {
				valid_links.append(link_id);
			}
		}
		set_links(valid_links);

		return valid_links;
	};
	
	void FlowAIPathnode::update_debug() {
		FlowAIManager* manager = FlowAIManager::get_singleton();
		String _pathnode_name = get_name();

		if (manager && pathnode_mesh_preview && pathnode_name_preview) {
			bool _debugMode = manager->get_draw_debug();
			pathnode_mesh_preview->set_visible(_debugMode);
			pathnode_name_preview->set_visible(_debugMode);
		}

		if (pathnode_mesh_preview) {
			Ref<Mesh> mesh = pathnode_mesh_preview->get_mesh();
			if (mesh.is_null()) return;
			Ref<StandardMaterial3D> mat = mesh->surface_get_material(0);
			if (mat.is_null()) return;

			// If pathnode is disabled, set a red color
			if (is_disabled()) { 
				mat->set_albedo(Color(0.5f, 0.2f, 0.2f));
				_pathnode_name = _pathnode_name + " (disabled)";
			}
			else {
				mat->set_albedo(get_layer_onwer()->get_layer_color());
			}
		}

		if (pathnode_name_preview) {
			pathnode_name_preview->set_text(_pathnode_name);
		}
	}
}