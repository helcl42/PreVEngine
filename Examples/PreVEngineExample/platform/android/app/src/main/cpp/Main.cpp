#include <../platform/android/android_native.h>

#include <string>
#include <vector>

// Forward declaration of main function
int PreVMain(int argc, char** argv);

void android_main(struct android_app* state)
{
    android_native_set_app_instance(state); // Set global android app instance
    android_fopen_set_asset_manager(state->activity->assetManager); // Re-direct fopen to read assets from our APK.

    std::vector<std::string> arguments{ android_native_get_launch_arguments("PreVEngineExample", { "backend", "remote", "validation" }) };
    std::vector<char*> argv;
    for (std::string& argument : arguments) {
        argv.push_back(argument.data());
    }
    PreVMain(static_cast<int>(argv.size()), argv.data()); // call the common main

    ANativeActivity_finish(state->activity);
}