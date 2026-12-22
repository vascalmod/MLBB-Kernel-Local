//
// Created by Carl Fritz Sudila on 2/1/25.
//

#ifndef NAZG_MOD_INCLUDES_H
#define NAZG_MOD_INCLUDES_H

#include <jni.h>
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_android.h"
#include "imgui_impl_opengl3.h"
#include "JavaFunc.h"

#include <unistd.h>
#include <cstdio>
#include <string>
#include <cstring>
#include <thread>

#include "Utils.h"
#include "Preferences.h"

#include <android/log.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <android/native_window_jni.h>
#include <queue>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/un.h>
#include "NazgGUI/NazgGUI.h"
#include "global.h"
#include "IconManager.h"
#include "NazgGUI/DraggableButton.h"
#include "NazgGUI/clipboard.h"

#include "Vector2.hpp"
#include "Vector3.hpp"
#include "Vector4.hpp"
#include "Quaternion.hpp"

#include "Il2CppCollections.h"
#include "Unity.h"
#include "hack/Offsets_Updated.h"
#include "hack/features.h"
#include "hack/GameSDK.h"
#include "hack/draw.h"
#include "hack/hack.h"
#include "hack/RoomInfo.h"

#include "renderer/Menu.h"
#include "mem/Backend.h"
#include "mem/KernelBackend.h"
#include "mem/SyscallBackend.h"

#endif //NAZG_MOD_INCLUDES_H