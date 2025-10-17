#include "MumblePlugin.h"

#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

#include <time.h>

#include <sqlite3.h>

MumbleAPI mumbleAPI;
mumble_plugin_id_t myPluginID;

struct VoiceEvent {
	VoiceEvent(const char* xxxname, bool talking)
		: name(xxxname)
		, when(time(nullptr))
		, talking(talking) {}

	std::string name;
	time_t when;
	bool talking;
};

std::thread workerThreadHandle;

std::mutex workerThreadLock{};
std::atomic_bool DIE(false);
std::vector<VoiceEvent> voiceEvents{};

void mumble_onUserTalkingStateChanged(mumble_connection_t connection, mumble_userid_t userID, mumble_talking_state_t talkingState) {
	const char* username;
	if (MUMBLE_EC_OK != mumbleAPI.getUserName(myPluginID, connection, userID, &username)) {
		return;
	}

	{
		VoiceEvent event(username, talkingState != MUMBLE_TS_PASSIVE);
		std::lock_guard<std::mutex> guard(workerThreadLock);
		voiceEvents.push_back(std::move(event));
	}

	mumbleAPI.freeMemory(myPluginID, username);
}

void workerThreadFunc() {
	sqlite3* db;
	int rc = sqlite3_open("test.db", &db);
	if (rc != SQLITE_OK) {
		// TODO:
	}
	sqlite3_exec(
		db,
		"\nPRAGMA synchronous = EXTRA;"
		"\nPRAGMA journal_mode = WAL;"
		"\nCREATE TABLE IF NOT EXISTS voice_events (id INT PRIMARY KEY, name TEXT NOT NULL, when TIMESTAMP NOT NULL, talking INT NOT NULL);",
		nullptr,
		nullptr,
		nullptr
	);

	sqlite3_stmt* stmt;
	rc = sqlite3_prepare_v2(db, "INSERT INTO voice_events (name, when, talking) VALUES(?, ?, ?);", -1, &stmt, nullptr);

	while (true) {
		using namespace std::chrono_literals;
		std::this_thread::sleep_for(500ms);

		std::vector<VoiceEvent> events;
		{
			std::lock_guard<std::mutex> guard(workerThreadLock);
			events = std::move(voiceEvents);
		}

		if (events.empty() && DIE.load()) {
			break;
		}

		for (auto& event : events) {
			char timebuf[100];
			struct tm t;
			gmtime_r(&event.when, &t);
			// TODO: milliseconds? fuck me, I hate C & C++
			strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", &t);

			sqlite3_bind_text(stmt, 1, event.name.c_str(), event.name.size(), nullptr);
			sqlite3_bind_text(stmt, 2, timebuf, -1, nullptr);
			sqlite3_bind_int(stmt, 3, event.talking);
			sqlite3_step(stmt);
			sqlite3_reset(stmt); // fuck checking for SQLITE_DONE...
		}
	}

	sqlite3_finalize(stmt);
	sqlite3_close(db);
}

mumble_error_t mumble_init(mumble_plugin_id_t pluginID) {
	myPluginID = pluginID;
	workerThreadHandle = std::thread(workerThreadFunc);
	return MUMBLE_STATUS_OK;
}

void mumble_shutdown() {
	DIE.store(true);
	workerThreadHandle.join();
}

struct MumbleStringWrapper mumble_getName() {
	static const char name[] = "mumble-client-plugin-to-log-voice-events";
	struct MumbleStringWrapper wrapper;
	wrapper.data = name;
	wrapper.size = sizeof(name) - 1;
	wrapper.needsReleasing = false;
	return wrapper;
}

mumble_version_t mumble_getAPIVersion() {
	return MUMBLE_PLUGIN_API_VERSION;
}

void mumble_registerAPIFunctions(void* apiStruct) {
	mumbleAPI = MUMBLE_API_CAST(apiStruct);
}
