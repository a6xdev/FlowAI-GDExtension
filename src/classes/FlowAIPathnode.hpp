#include "../FlowAI.hpp"
#include <godot_cpp/classes/label3d.hpp>

namespace FlowAI {
	class FlowAILayer;

	// Why a Marker3D and not a Node3D? because is more easy select an marker3D in Godot Editor.
	class FlowAIPathnode : public Marker3D {
		GDCLASS(FlowAIPathnode, Marker3D)
	public:
		FlowAIPathnode();
		~FlowAIPathnode();

		void create_next_pathnode();
		void snap_to_ground();
		void update_debug();

		void set_pathnode_name(String _name) {
			set_name(_name);
			pathnode_name_preview->set_text(_name);
		}

		void set_disabled(bool _value) { m_disabled = _value; update_debug(); }
		void set_bidirectional(bool _value) { m_bidirectional = _value; };
		void set_weight_scale(float _value) { m_weight_scale = _value; };

		void set_id(int32_t _id) { m_id = _id; };
		void set_prev_node_id(int32_t _id) { m_prev_pathnode_id = _id; };
		void set_links(PackedInt32Array _links) { m_links = _links; };
		void set_sector_id(unsigned int _id) { m_sector_id = _id; };
		void set_sector_coord(Vector2i _sector) { m_sector_coord = _sector; };
		void set_pathnode_debug(bool _value);

		bool is_disabled() const { return m_disabled; }
		bool is_bidirectional() const { return m_bidirectional; };
		float get_weight_scale() const { return m_weight_scale; };

		int32_t get_id() const { return m_id; };
		FlowAILayer* get_layer_onwer() const { return Object::cast_to<FlowAILayer>(get_parent()); }
		int32_t get_prev_node_id() const { return m_prev_pathnode_id; };
		PackedStringArray get_links_name();
		PackedInt32Array get_links_id(bool _sanitize_links = false);
		PackedInt32Array get_links() const { return m_links; };
		unsigned int get_sector_id() const { return m_sector_id; }
		Vector2i get_sector_coord() const { return m_sector_coord; };
	protected:
		static void _bind_methods();
		void _notification(int p_what);
	private:
		MeshInstance3D* pathnode_mesh_preview = nullptr;
		Label3D* pathnode_name_preview = nullptr;

		bool m_disabled = false;
		bool m_bidirectional = true;
		float m_weight_scale = 1.0;

		int32_t m_id = 0;
		int32_t m_prev_pathnode_id = -1;
		unsigned int m_sector_id = 0;
		Vector2i m_sector_coord = Vector2i(0.0, 0.0);
		PackedInt32Array m_links;
	};
}