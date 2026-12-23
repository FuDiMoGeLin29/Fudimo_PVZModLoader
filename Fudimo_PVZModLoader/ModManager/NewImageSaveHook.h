#pragma once
class SaveGameContext;
class NewImageSaveHook {
public:
    static void Init();
    static void SkipImage(SaveGameContext* theSave);
};