#include "../FlowAI.hpp"


namespace FlowAI {
	class FlowAIPathnode;
	class FlowAILayer;
	class FlowAIBakeData;

	// ----------------------------------------- //
	// manager the sections and pathnodes
	// ----------------------------------------- //
	class FlowAIManager : public Node {
		GDCLASS(FlowAIManager, Node)
	public:
		FlowAIManager();
		~FlowAIManager();
		static FlowAIManager* get_singleton() { return singleton; }

		void bake_sections();
		void create_layer();
		void connect_pathnodes(FlowAIPathnode* _fromNode, FlowAIPathnode* _toNode);
		void disconnect_pathnodes(FlowAIPathnode* _fromNode, FlowAIPathnode* _toNode);

		void set_section_size(uint16_t _value) { section_size = _value; }
		void set_section_rows(uint16_t _value) { section_rows = _value; }
		void set_section_cols(uint16_t _value) { section_cols = _value; }
		void set_draw_debug(bool _value);

		AStar3D* get_macro_astar() const { return astar_macro; }
		uint16_t get_section_size() const { return section_size; }
		uint16_t get_section_rows() const { return section_rows; }
		uint16_t get_section_cols() const { return section_cols; }
		bool get_draw_debug() const { return m_draw_debug; }

		std::unordered_map<unsigned int, FlowAISector> get_sectors_list();
		std::vector<FlowAILayer*> get_layers_list();
		std::vector<FlowAIPathnode*> get_pathnode_list();
		HashMap<uint32_t, FlowAIPathnode*> get_pathnode_ids_map();
		HashMap<String, FlowAIPathnode*> get_pathnode_names_map();

		FlowAILayer* get_layer_by_name(const StringName& _layer_name);
		FlowAISector* get_sector_by_id(uint32_t _id) const;
		FlowAISector* get_sector_by_coord(Vector2i _coord) const;
		FlowAISector* get_sector_by_pos(Vector3 _pos) const;
		FlowAISector* get_closest_sector_by_pos_that_have_pathnode(Vector3 _pos) const;
	protected:
		static void _bind_methods();
		void _notification(int p_what);
	private:
		static FlowAIManager* singleton;

		AStar3D* astar_macro = nullptr;
		int section_size = 64;
		int section_rows = 8;
		int section_cols = 8;
		bool m_draw_debug = false;

		// FlowAIManager Previews
		MeshInstance3D* grid_preview = nullptr;
		Ref<ImmediateMesh> imm_grid_mesh;

		MeshInstance3D* pathnode_connections_preview = nullptr;
		Ref<ImmediateMesh> imm_pathnode_connections_mesh;

		void _setup_macro_astar(); // Setup micro (sections) and macro (pathnode) AStar3D.
		void _draw_section_debug(float _height);
		void _draw_pathnode_links();

		Vector2i _get_section_coords(Vector3 _global_pos) const;
		bool _is_within_grid_bounds(Vector2i p_coords) const;
	};
}