#include "glib.h"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <exception>
#include <gio/gio.h>
#include <iostream>
#include <vector>


bool is_already_running(const std::string& app_name) {
	// i use linux, therefore i can use pgrep to check if an app already running or not.
	const std::string cmd = "pgrep -x \"" + app_name + "\" > /dev/null";
	const auto res = system(cmd.c_str());
	return res == 0;
}

int main() {
	std::vector<GAppInfo*> app_vec;
	GList* apps = g_app_info_get_all();
	for(GList* l = apps; l; l = l->next) {
		GAppInfo* app = G_APP_INFO(l->data);
		if(g_app_info_should_show(app)) {
			//std::cout << g_app_info_get_display_name(app) << '\n';
			app_vec.push_back(app);
		}
	}

	for(size_t i = 1; const auto& app : app_vec) {
		std::cout << i << "-) " << g_app_info_get_display_name(app) << '\n';
		++i;
	}

	std::string choose;
	std::cout << "> ";

	if(!(std::cin >> choose)) {
		if(std::cin.eof()) return 1;
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	}

	

	bool is_int = false;
	size_t c_idx {0};
	try {
		c_idx = std::stoi(choose.c_str());
		is_int = true;
	} catch(const std::exception& ex) {
		is_int = false;
	}

	if(is_int && c_idx > 0 && c_idx <= app_vec.size()) {
		GAppInfo* app = app_vec[c_idx - 1];
		const std::string app_name = g_app_info_get_display_name(app);
		//std::cout << "launching: " << app_name;

		if(is_already_running(g_app_info_get_executable(app))) {
			std::cerr << "error: program " << app_name << " is already running" << '\n';
			return 1;
		}
		std::cout <<"launching: "<<app_name;
		GError* err = nullptr;
		if(!g_app_info_launch(app, nullptr, nullptr, &err)) {
			std::cerr << "error: " << err->message << '\n';
			g_error_free(err);
		}

		//std::cout << "launching: " << app_name;
		GDBusConnection* bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr);
		if(bus) {
			g_dbus_connection_flush_sync(bus, nullptr, nullptr);
			g_object_unref(bus);
		}
	}

	if(!is_int) {
		for(const auto& entry : app_vec) {
			std::string app_name = g_app_info_get_display_name(entry);
			std::string l_app_name = app_name;
			std::transform(l_app_name.begin(), l_app_name.end(), l_app_name.begin(),
					[](unsigned char c) {return std::tolower(c);});
			if(l_app_name == choose) {
				GAppInfo* app = entry;
				//std::cout << "launching: " << app_name;

				if(is_already_running(g_app_info_get_executable(app))) {
					std::cerr << "error: program " << app_name << " is already running." << '\n';
					return 1;
				}

				std::cout << "launching: " << app_name;
				GError* err = nullptr;
				if(!g_app_info_launch(app, nullptr, nullptr, &err)) {
					std::cerr << "error: " << err->message << '\n';
					g_error_free(err);
				}

				GDBusConnection* bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr);
				if(bus) {
					g_dbus_connection_flush_sync(bus, nullptr, nullptr);
					g_object_unref(bus);
				}
			}
		}
	}

	g_list_free_full(apps, g_object_unref);

	return 0;
}
