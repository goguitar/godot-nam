extends Control

const AMPS_DIR := "res://models/amps"
const CABS_DIR := "res://models/cabinets"
const PRE_FX_DIR := "res://models/pre_fx"
const POST_FX_DIR := "res://models/post_fx"
const DATASET_DIR := "res://test_data/rock_guitar"
const TARGET_BUS_NAME := "Guitar Input"

@onready var amps_list: ItemList = $AmpsPanel/AmpsVBox/AmpsList
@onready var cabs_list: ItemList = $CabsPanel/CabsVBox/CabsList
@onready var pre_fx_list: ItemList = $PrePanel/PreVBox/PreFxList
@onready var post_fx_list: ItemList = $PostPanel/PostVBox/PostFxList
@onready var dataset_files: OptionButton = $CenterPanel/CenterVBox/DatasetFiles
@onready var status_label: Label = $CenterPanel/CenterVBox/StatusLabel
@onready var vu_left: ProgressBar = $CenterPanel/CenterVBox/VuLeft
@onready var vu_right: ProgressBar = $CenterPanel/CenterVBox/VuRight
@onready var player: AudioStreamPlayer = $AudioPlayer

var _bus_index: int = -1
var _dataset_paths: Array[String] = []
var _test_mode: bool = false


func _ready() -> void:
	_test_mode = OS.get_cmdline_args().has("--nam-demo-test")
	_bus_index = AudioServer.get_bus_index(TARGET_BUS_NAME)
	if _bus_index == -1:
		status_label.text = "Missing '%s' bus. Check default_bus_layout.tres." % TARGET_BUS_NAME
	else:
		player.bus = TARGET_BUS_NAME
	_scan_all_lists()
	$CenterPanel/CenterVBox/Buttons/RefreshButton.pressed.connect(_scan_all_lists)
	$CenterPanel/CenterVBox/Buttons/ApplyAmpButton.pressed.connect(_apply_selected_amp)
	$CenterPanel/CenterVBox/Buttons/PlayButton.pressed.connect(_play_selected_dataset_file)
	$CenterPanel/CenterVBox/Buttons/StopButton.pressed.connect(_stop_audio)
	if _test_mode:
		call_deferred("_run_scene_tests")


func _process(_delta: float) -> void:
	if _bus_index < 0:
		vu_left.value = 0
		vu_right.value = 0
		return
	var left_db := AudioServer.get_bus_peak_volume_left_db(_bus_index, 0)
	var right_db := AudioServer.get_bus_peak_volume_right_db(_bus_index, 0)
	vu_left.value = _db_to_meter(left_db) * 100.0
	vu_right.value = _db_to_meter(right_db) * 100.0


func _scan_all_lists() -> void:
	_fill_item_list(amps_list, _scan_dir(AMPS_DIR, [".nam"]))
	_fill_item_list(cabs_list, _scan_dir(CABS_DIR, [".wav", ".aif", ".aiff", ".flac"]))
	_fill_item_list(pre_fx_list, _scan_dir(PRE_FX_DIR, [".json", ".preset", ".toml"]))
	_fill_item_list(post_fx_list, _scan_dir(POST_FX_DIR, [".json", ".preset", ".toml"]))

	_dataset_paths = _scan_dir(DATASET_DIR, [".wav", ".ogg", ".mp3"])
	dataset_files.clear()
	for path in _dataset_paths:
		dataset_files.add_item(path.get_file())
	if dataset_files.item_count > 0:
		dataset_files.select(0)

	if _find_nam_effect() == null:
		status_label.text = "Add AudioEffectNAM manually to bus '%s' before applying amps." % TARGET_BUS_NAME
	else:
		status_label.text = "AudioEffectNAM found on '%s'. Select amp and click Apply." % TARGET_BUS_NAME


func _scan_dir(path: String, extensions: Array[String]) -> Array[String]:
	var out: Array[String] = []
	var dir := DirAccess.open(path)
	if dir == null:
		return out
	dir.list_dir_begin()
	while true:
		var file_name := dir.get_next()
		if file_name == "":
			break
		if dir.current_is_dir():
			continue
		var ext := ".%s" % file_name.get_extension().to_lower()
		if extensions.has(ext):
			out.append(path.path_join(file_name))
	dir.list_dir_end()
	out.sort()
	return out


func _fill_item_list(list: ItemList, paths: Array[String]) -> void:
	list.clear()
	for path in paths:
		list.add_item(path.get_file())
		list.set_item_metadata(list.item_count - 1, path)
	if list.item_count > 0:
		list.select(0)


func _find_nam_effect() -> Object:
	if _bus_index < 0:
		return null
	for idx in range(AudioServer.get_bus_effect_count(_bus_index)):
		var fx := AudioServer.get_bus_effect(_bus_index, idx)
		if fx == null:
			continue
		if fx.get_class() == "AudioEffectNAM":
			return fx
	return null


func _apply_selected_amp() -> void:
	if amps_list.get_selected_items().is_empty():
		status_label.text = "No amp selected."
		return
	var selected := amps_list.get_selected_items()[0]
	var model_path := String(amps_list.get_item_metadata(selected))
	var fx := _find_nam_effect()
	if fx == null:
		status_label.text = "AudioEffectNAM not found on '%s'." % TARGET_BUS_NAME
		return
	fx.set("model_path", model_path)
	var last_error := String(fx.call("get_last_error"))
	if last_error.is_empty():
		status_label.text = "Applied NAM model: %s" % model_path.get_file()
	else:
		status_label.text = "Model apply error: %s" % last_error


func _play_selected_dataset_file() -> void:
	if dataset_files.item_count == 0:
		status_label.text = "No rock guitar dataset files in %s." % DATASET_DIR
		return
	var idx := dataset_files.get_selected()
	if idx < 0 or idx >= _dataset_paths.size():
		idx = 0
	var path := _dataset_paths[idx]
	var stream := ResourceLoader.load(path)
	if stream == null or not (stream is AudioStream):
		status_label.text = "Failed to load audio stream: %s" % path
		return
	player.stream = stream
	player.play()
	status_label.text = "Playing dataset file: %s" % path.get_file()


func _stop_audio() -> void:
	player.stop()
	status_label.text = "Playback stopped."


func _db_to_meter(db: float) -> float:
	if db <= -60.0:
		return 0.0
	if db >= 0.0:
		return 1.0
	return (db + 60.0) / 60.0


func _run_scene_tests() -> void:
	var failures: Array[String] = []
	if not ClassDB.class_exists("AudioEffectNAM"):
		failures.append("AudioEffectNAM class is not registered.")
	if amps_list.item_count == 0:
		failures.append("No .nam files found in %s." % AMPS_DIR)
	if cabs_list.item_count == 0:
		failures.append("No cabinet IR files found in %s." % CABS_DIR)
	if dataset_files.item_count == 0:
		failures.append("No dataset audio files found in %s." % DATASET_DIR)
	if _find_nam_effect() == null:
		failures.append("AudioEffectNAM is not manually added to bus '%s'." % TARGET_BUS_NAME)

	if failures.is_empty():
		print("NAM demo test: PASS")
		get_tree().quit(0)
		return

	for f in failures:
		push_error("NAM demo test failure: %s" % f)
	get_tree().quit(1)
