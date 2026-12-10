#include <list>
#include <vector>
#include <cstring>
#include <pthread.h>
#include <thread>
#include <cstring>
#include <string>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.hpp"
#include "Menu/Menu.hpp"
#include "Menu/Jni.hpp"
#include "Includes/Macros.h"
#include "dobby.h"

int scoreMul = 1, coinsMul = 1;
// Смещения из dump.cs (arm64-v8a)
#define OFFSET_GET_GAME_CONTROLLER      0x15608FC
#define OFFSET_INCREASE_MONEY           0xA7030C
#define OFFSET_ADD_ADVICE               0x9504B4
#define OFFSET_INCREASE_BRANCH          0xA7039C
#define OFFSET_UPGRADE_BUILDING         0xA705F0
#define OFFSET_CHEAT_WIN                0xA6EC84

void* (*get_GameController)();
void (*IncreaseMoney)(void* session, int amount);
void (*AddAdviceAmount)(void* adviceManager, int amount);
void (*IncreaseBranchLevel)(void* session, int id, int amount);
bool (*TryIncreaseBuildingLevel)(void* session, int id);
void (*CheatWinGame)(void* session);

void* GetCurrentSession() {
    if (!get_GameController) return nullptr;
    void* gc = get_GameController();
    if (!gc) return nullptr;
    return *(void**)((uintptr_t)gc + 0x20);
}

void* GetHelpAdviceManager() {
    if (!get_GameController) return nullptr;
    void* gc = get_GameController();
    if (!gc) return nullptr;
    return *(void**)((uintptr_t)gc + 0x28);
}


// Do not change or translate the first text unless you know what you are doing
// Assigning feature numbers is optional. Without it, it will automatically count for you, starting from 0
// Assigned feature numbers can be like any numbers 1,3,200,10... instead in order 0,1,2,3,4,5...
// ButtonLink, Category, RichTextView and RichWebView is not counted. They can't have feature number assigned
// Toggle, ButtonOnOff and Checkbox can be switched on by default, if you add True_. Example: CheckBox_True_The Check Box
// To learn HTML, go to this page: https://www.w3schools.com/

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("Toggle_No death"),
        	OBFUSCATE("Category_Дебаг-меню Империи"),
        	OBFUSCATE("1_Button_+100 000 Денег"),
        	OBFUSCATE("2_Button_+10 Подсказок"),
        	OBFUSCATE("3_Button_Прокачать структуры (+1 ур.)"),
        	OBFUSCATE("4_Button_Улучшить постройки (+1 ур.)"),
        	OBFUSCATE("5_Button_Мгновенная победа"),

    };

    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

bool btnPressed = false;

//Target main lib here
#define targetLibName OBFUSCATE("libil2cpp.so")

void Changes(JNIEnv *env, jclass clazz, jobject obj, jint featNum, jstring featName, jint value, jlong Lvalue, jboolean boolean, jstring text) {

    switch (featNum) {
        case 1: {
            void* session = GetCurrentSession();
            if (session && IncreaseMoney) IncreaseMoney(session, 100000);
            break;
        }
        case 2: {
            void* manager = GetHelpAdviceManager();
            if (manager && AddAdviceAmount) AddAdviceAmount(manager, 10);
            break;
        }
        case 3: {
            void* session = GetCurrentSession();
            if (session && IncreaseBranchLevel) {
                for (int id = 0; id <= 20; id++) {
                    IncreaseBranchLevel(session, id, 1);
                }
            }
            break;
        }
        case 4: {
            void* session = GetCurrentSession();
            if (session && TryIncreaseBuildingLevel) {
                for (int id = 0; id <= 30; id++) {
                    TryIncreaseBuildingLevel(session, id);
                }
            }
            break;
        }
        case 5: {
            void* session = GetCurrentSession();
            if (session && CheatWinGame) CheatWinGame(session);
            break;
        }
        default:
            break;
    }
}

// we will run our hacks in a new thread so our while loop doesn't block process main thread
void hack_thread() {
    // This loop should be always enabled in unity game
    // because libil2cpp.so is not loaded into memory immediately.
    while (!isLibraryLoaded(targetLibName)) {
        sleep(1); // Wait for target lib be loaded.
    }

#if defined(__aarch64__)
    get_GameController = (void* (*)()) getAbsoluteAddress(targetLibName, OBFUSCATE("0x15608FC"));
    IncreaseMoney = (void (*)(void*, int)) getAbsoluteAddress(targetLibName, OBFUSCATE("0xA7030C"));
    AddAdviceAmount = (void (*)(void*, int)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x9504B4"));
    IncreaseBranchLevel = (void (*)(void*, int, int)) getAbsoluteAddress(targetLibName, OBFUSCATE("0xA7039C"));
    TryIncreaseBuildingLevel = (bool (*)(void*, int)) getAbsoluteAddress(targetLibName, OBFUSCATE("0xA705F0"));
    CheatWinGame = (void (*)(void*)) getAbsoluteAddress(targetLibName, OBFUSCATE("0xA6EC84"));
#endif

    LOGI(OBFUSCATE("Done"));
}

__attribute__((constructor))
void lib_main() {
    std::thread(hack_thread).detach();
}
