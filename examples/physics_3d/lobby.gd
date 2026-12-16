extends Node

signal status_changed(text: String)
signal mesh_ready(players: PackedInt32Array)

const LOBBY_PORT := 47140
const MESH_PORT := 47400
const MAX_PLAYERS := 8

var expected_players := 0
var host_address := ""
var roster: Array = []
var mesh: ENetMultiplayerPeer
var pending: Dictionary = {}


func host(players: int) -> Error:
	expected_players = players
	var peer := ENetMultiplayerPeer.new()
	var error := peer.create_server(LOBBY_PORT, players - 1)
	if error != OK:
		return error

	multiplayer.multiplayer_peer = peer
	multiplayer.peer_connected.connect(_on_lobby_peer_connected)
	report_waiting()
	return OK


func join(address: String) -> Error:
	host_address = address
	var peer := ENetMultiplayerPeer.new()
	var error := peer.create_client(address, LOBBY_PORT)
	if error != OK:
		return error

	multiplayer.multiplayer_peer = peer
	status_changed.emit("Connecting to %s..." % address)
	return OK


func _on_lobby_peer_connected(_peer: int) -> void:
	report_waiting()
	if multiplayer.get_peers().size() < expected_players - 1:
		return

	multiplayer.peer_connected.disconnect(_on_lobby_peer_connected)
	var lobby := multiplayer.multiplayer_peer as ENetMultiplayerPeer
	roster = [[1, ""]]
	for peer in multiplayer.get_peers():
		roster.append([peer, lobby.get_peer(peer).get_remote_address()])

	multiplayer.peer_disconnected.connect(_on_lobby_peer_left)
	receive_roster.rpc(roster)


func _on_lobby_peer_left(_peer: int) -> void:
	if multiplayer.get_peers().is_empty():
		multiplayer.peer_disconnected.disconnect(_on_lobby_peer_left)
		build_mesh()


func report_waiting() -> void:
	status_changed.emit("Hosting: %d/%d players" % [multiplayer.get_peers().size() + 1, expected_players])


@rpc("authority", "call_remote", "reliable")
func receive_roster(new_roster: Array) -> void:
	roster = new_roster
	build_mesh.call_deferred()


func build_mesh() -> void:
	var local_id := multiplayer.get_unique_id()
	mesh = ENetMultiplayerPeer.new()
	mesh.create_mesh(local_id)
	multiplayer.multiplayer_peer = mesh

	var local_index := index_of(local_id)
	for index in roster.size():
		if index == local_index:
			continue

		var port := MESH_PORT + mini(index, local_index) * MAX_PLAYERS + maxi(index, local_index)
		var connection := ENetConnection.new()
		if local_index < index:
			connection.create_host_bound("*", port, 1)
		else:
			connection.create_host(1)
			connection.connect_to_host(address_of(index), port)
		pending[roster[index][0]] = connection

	status_changed.emit("Connecting to %d players..." % pending.size())


func _process(_delta: float) -> void:
	if pending.is_empty():
		return

	for peer in pending.keys():
		var event: Array = pending[peer].service()
		if event[0] == ENetConnection.EVENT_CONNECT:
			mesh.add_mesh_peer(peer, pending[peer])
			pending.erase(peer)

	if not pending.is_empty():
		return

	status_changed.emit("")

	var players := PackedInt32Array()
	for entry in roster:
		players.append(entry[0])
	mesh_ready.emit(players)


func index_of(peer: int) -> int:
	for index in roster.size():
		if roster[index][0] == peer:
			return index
	return -1


func address_of(index: int) -> String:
	return host_address if index == 0 else roster[index][1]
