extends CharacterBody2D

@export var move_speed: float = 220.0
@export var jump_velocity: float = -420.0
@export var gravity: float = 980.0

var health: int = 100
var score: int = 0
var _move_axis: float = 0.0
var _jump_queued: bool = false
var _dash_cooldown: float = 0.0

signal health_changed(value: int)
signal score_changed(value: int)

func _physics_process(delta: float) -> void:
	if not is_on_floor():
		velocity.y += gravity * delta

	var axis := _move_axis
	if Input.is_action_pressed("ui_left"):
		axis = -1.0
	elif Input.is_action_pressed("ui_right"):
		axis = 1.0

	velocity.x = axis * move_speed
	if (_jump_queued or Input.is_action_just_pressed("ui_accept")) and is_on_floor():
		velocity.y = jump_velocity
	_jump_queued = false

	if _dash_cooldown > 0.0:
		_dash_cooldown -= delta

	move_and_slide()

func on_move(axis: float) -> void:
	_move_axis = clampf(axis, -1.0, 1.0)

func on_jump() -> void:
	_jump_queued = true

func on_dash() -> void:
	if _dash_cooldown > 0.0:
		return
	velocity.x = signf(_move_axis if absf(_move_axis) > 0.1 else 1.0) * move_speed * 2.2
	_dash_cooldown = 0.45

func on_fire() -> void:
	score += 10
	score_changed.emit(score)

func take_damage(amount: int) -> void:
	health = maxi(0, health - amount)
	health_changed.emit(health)
