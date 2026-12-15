extends CanvasLayer

@onready var health_label: Label = $SafeArea/Content/RootLayout/TopBar/HealthLabel
@onready var health_bar: ProgressBar = $SafeArea/Content/RootLayout/TopBar/HealthBar
@onready var score_label: Label = $SafeArea/Content/RootLayout/TopBar/ScoreLabel
@onready var jump_button: Button = $SafeArea/Content/RootLayout/BottomBar/LeftActions/JumpButton
@onready var dash_button: Button = $SafeArea/Content/RootLayout/BottomBar/LeftActions/DashButton
@onready var fire_button: Button = $SafeArea/Content/RootLayout/BottomBar/RightActions/FireButton
@onready var left_button: Button = $SafeArea/Content/RootLayout/BottomBar/LeftActions/LeftButton
@onready var right_button: Button = $SafeArea/Content/RootLayout/BottomBar/LeftActions/RightButton

@export var player_path: NodePath = ^"../World/Player"

var _player: CharacterBody2D

func _ready() -> void:
	_player = get_node_or_null(player_path) as CharacterBody2D
	jump_button.pressed.connect(_on_jump)
	dash_button.pressed.connect(_on_dash)
	fire_button.pressed.connect(_on_fire)
	left_button.button_down.connect(func() -> void: _set_move(-1.0))
	left_button.button_up.connect(func() -> void: _set_move(0.0))
	right_button.button_down.connect(func() -> void: _set_move(1.0))
	right_button.button_up.connect(func() -> void: _set_move(0.0))
	if _player and _player.has_signal("health_changed"):
		_player.health_changed.connect(_on_health)
		_player.score_changed.connect(_on_score)
	_on_health(100)
	_on_score(0)

func _set_move(axis: float) -> void:
	if _player and _player.has_method("on_move"):
		_player.on_move(axis)

func _on_jump() -> void:
	if _player and _player.has_method("on_jump"):
		_player.on_jump()

func _on_dash() -> void:
	if _player and _player.has_method("on_dash"):
		_player.on_dash()

func _on_fire() -> void:
	if _player and _player.has_method("on_fire"):
		_player.on_fire()

func _on_health(value: int) -> void:
	health_label.text = "HP %d" % value
	health_bar.value = float(value)

func _on_score(value: int) -> void:
	score_label.text = "Score %d" % value
