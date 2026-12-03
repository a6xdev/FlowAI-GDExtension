#ifndef FLOW_AI_EDITOR_PLUGIN_H
#define FLOW_AI_EDITOR_PLUGIN_H

#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/editor_inspector.hpp>
#include <godot_cpp/classes/editor_property.hpp>
#include <godot_cpp/classes/editor_inspector_plugin.hpp>
#include <godot_cpp/classes/editor_selection.hpp>
#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/editor_plugin.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/label.hpp>
#include "FlowAI.hpp"

using namespace godot;

namespace FlowAI {
	class FlowAIPathnode;

	// Nodes Inspector
	class FlowAIEditorInspector : public EditorInspectorPlugin {
		GDCLASS(FlowAIEditorInspector, EditorInspectorPlugin)
	public:
		bool _can_handle(Object* p_object) const override;
		void _parse_begin(Object* p_object) override;

	protected:
		static void _bind_methods();
	private:
		Object* target_node = nullptr;

		void _parser_two_pathnodes(FlowAIPathnode* node_a, FlowAIPathnode* node_b);
		void _parse_manager(Object* target_node);
		void _parse_layer(Object* target_node);
		void _parse_pathnode(Object* target_node);
		void _parse_agent_3d(Object* target_node);

		void connect_pathnodes();
		void disconnect_pathnodes();
		void create_layer();
		void create_pathnode();
		void create_next_pathnode();
		void snap_all_pathnodes_to_ground();
		void snap_to_ground();
	};

	// FlowAI Editor
	class FlowAIEditorPlugin : public EditorPlugin {
		GDCLASS(FlowAIEditorPlugin, EditorPlugin)
	public:
		FlowAIEditorPlugin();
		~FlowAIEditorPlugin();

		virtual bool _handles(Object* p_object) const override;
		virtual void _make_visible(bool p_visible) override;
		virtual void _edit(Object* p_object) override;
	protected:
		static void _bind_methods();
	private:
		Object* node_selected = nullptr;
		Ref<FlowAIEditorInspector> flowai_inspector;
	};
}

#endif