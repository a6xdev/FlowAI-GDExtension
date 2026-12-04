extends Node

const ACTOR_NPC = preload("uid://cindd01yuqmwl")

@export var active:bool = true
@export var count:int = 32
@export var range:Vector2 = Vector2(50, 50)
@export var layer_name:String = "FlowAILayer"

var npcs:Array[ActorNPC] = []

func _enter_tree() -> void:
	if not active: return
	
	for each in range(count):
		var new_npc = ACTOR_NPC.instantiate()
		npcs.append(new_npc)
	
func _ready() -> void:
	if not active: return
	
	for each in npcs:
		add_child(each)
		var random_x:float = randf_range(-range.x, range.y)
		var random_z:float = randf_range(-range.x, range.y)
		each.global_position = Vector3(random_x, 0.571, random_z)
