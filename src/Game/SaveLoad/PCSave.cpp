#include "pcsave.h"
#include "GenericGameStorage.h"
#include "../Core/FileMgr.h"
#include "../Renderer/font.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include <stdio.h>
#include <string.h>
// the original's file works out Camera.h and handlingMgr.h's constants at startup (851c30-851cd0, #383)
#include "../Core/Camera.h"
#include "../Vehicles/handlingMgr.h"

// InitUserDirectories, not in Android: PC calls it where Android calls CFileMgr::SetDirMyDocuments
#include "../win/osw.h"

#ifdef __SWITCH__
void CarlNXFreecamEnd(const char *reason, bool restoreCamera);  // CarlNXDebugMenu.cpp
#endif

C_PcSave PcSaveHelper;
// in .bss here, where Android initialises it to "GTASAsf"
char DefaultPCSaveFileName[MAX_PATH];
char TopLineEmptyFile[27] = "THIS FILE IS NOT VALID YET";

// The numbers left bare in this file (#4452) are Android's literals too: TopLineEmptyFile's size (its text and NUL),
// DeleteSlot's unused 300000 (the DWARF's constant) and the months 1 to 12 of the save's date, each with its MONTHn key

void C_PcSave::SetSaveDirectory(const char *pDirName)
{
    sprintf(DefaultPCSaveFileName, "%s\\%s", pDirName, "GTASAsf");
}

#ifdef __SWITCH__
extern "C" void PortSwitchLog(const char *format, ...);

// a file's size, or -1 if there is none
static int32 GetSaveFileSize(const char *pFile)
{
    s_native FileHandle = CFileMgr::OpenFile(pFile, "rb");
    if (!FileHandle)
        return -1;
    const int32 Size = CFileMgr::GetTotalSize(FileHandle);
    CFileMgr::CloseFile(FileHandle);
    return Size;
}

// A save replaces its slot's file by way of a backup (win32.cpp's MoveFileExA). One cut short between the two renames
// leaves the slot without a file: the backup is its save, and gets its name back. So it does when the slot's file is
// the shorter one, as every save has the same size: the power went before all of it was on the card. Beside a whole
// file, a backup is only what couldn't be deleted
static void RecoverSlotFile(const char *pSlotFile)
{
    char Backup[MAX_PATH + sizeof(PORT_REPLACED_SUFFIX)];

    sprintf(Backup, "%s%s", pSlotFile, PORT_REPLACED_SUFFIX);
    if (GetFileAttributesA(Backup) == INVALID_FILE_ATTRIBUTES)
        return;
    const int32 SlotSize = GetSaveFileSize(pSlotFile);
    if (SlotSize >= 0 && SlotSize >= GetSaveFileSize(Backup))
    {
        DeleteFileA(Backup);
        return;
    }
    if (SlotSize >= 0)
        DeleteFileA(pSlotFile);
    if (MoveFileExA(Backup, pSlotFile, 0))
        PortSwitchLog("[Save] the slot's save was put back from its backup: %s", pSlotFile);
    else
        PortSwitchLog("[Save] the slot's save could not be put back: %s", Backup);
}
#endif

Int8 C_PcSave::SaveSlot(int8 SlotNum)
{
#ifdef __SWITCH__
    PortSwitchLog("[Save] SaveSlot(%d) started", (int)(SlotNum + 1));
    // the save holds the time scale and the camera's settings: none of Freecam's may be among them
    CarlNXFreecamEnd("a save is written", true);
#endif
    CGenericGameStorage::MakeValidSaveName(SlotNum);
    PcSaveHelper.ErrorCode = NO_ERR_SUCCESS;
    InitUserDirectories();
    CGenericGameStorage::DoGameSpecificStuffBeforeSave();

    if (CGenericGameStorage::GenericSave(0))
    {
#ifdef __SWITCH__
        PortSwitchLog("[Save] SaveSlot(%d) succeeded", (int)(SlotNum + 1));
#endif
        return NO_ERR_SUCCESS;
    }

#ifdef __SWITCH__
    PortSwitchLog("[Save] SaveSlot(%d) FAILED (ErrorCode=%d)", (int)(SlotNum + 1), (int)PcSaveHelper.ErrorCode);
#endif
    return SAVE_NOT_SUCCESS_WRITE_ERR;
}

void C_PcSave::GenerateGameFilename(int SlotIndex, char *pString)
{
    sprintf(pString, "%s%i%s", DefaultPCSaveFileName, SlotIndex + 1, ".b");
}

bool C_PcSave::DeleteSlot(int8 SlotNumber)
{
    PcSaveHelper.ErrorCode = NO_ERR_SUCCESS;

    char FileToUse[MAX_PATH];
    s_native FileHandle = 0;
    int AmountWritten = 0;  // AmountWritten, AmountToGo unused: libGTASA's DWARF (452 const 0, 453 const 300000)
    int AmountToGo = 300000;

    sprintf(FileToUse, "%s%i.b", DefaultPCSaveFileName, SlotNumber + 1);

#ifdef __SWITCH__
    RecoverSlotFile(FileToUse);  // no backup may bring back a deleted save
#endif
    DeleteFileA(FileToUse);

    FileHandle = CFileMgr::OpenFile(FileToUse, "rb");
    if (FileHandle)
    {
        CFileMgr::CloseFile(FileHandle);
        return false;
    }

    return true;
}

// the file's out-of-line copies of GetSlotPC (619020) and GetSlotFileNamePC (619030) show it used them, but not where:
// they're used here for every ms_Slots write and ms_SlotFileName access, which compile the same as the arrays.
// GetSlotPC is libGTASA's (GenericGameStorage.h:202, returning int32 *), which Android's text never calls
void C_PcSave::PopulateSlotInfo()
{
    char FileToOpen[MAX_PATH];
    char SaveDateTime[SAVE_SLOT_DATE_LENGTH];
    int SlotIndex;
    s_native FileHandle = 0;
    char *MonthName = NULL;
    bool FileDataNotCorrupt = true;  // unused: libGTASA's DWARF (202, const 1)
    char *TempCorruptedMessage;  // the original's DWARF names it and declares it here
    CSimpleVariablesSaveStructure slotData;

    PcSaveHelper.ErrorCode = NO_ERR_SUCCESS;

    for (SlotIndex = 0; SlotIndex < NUM_SAVE_SLOTS; SlotIndex++)
    {
        *CGenericGameStorage::GetSlotPC(SlotIndex) = SLOT_FREE;
        CGenericGameStorage::GetSlotFileNamePC(SlotIndex)[0] = 0;
        CGenericGameStorage::ms_SlotSaveDate[SlotIndex][0] = 0;
    }

    for (SlotIndex = 0; SlotIndex < NUM_SAVE_SLOTS; SlotIndex++)
    {
        GenerateGameFilename(SlotIndex, FileToOpen);

#ifdef __SWITCH__
        RecoverSlotFile(FileToOpen);
#endif
        FileHandle = CFileMgr::OpenFile(FileToOpen, "rb");

        if (FileHandle)
        {
            // past the first block's tag ("BLOCK")
            CFileMgr::Seek(FileHandle, SAVE_BLOCK_TAG_LENGTH, 0);
            // (fix) PC took slotData as read even when the file was shorter (an empty file from a save on a full
            // disk): its mission name and date were whatever the stack held. A short file's are empty, so the slot is
            // listed, and CheckDataNotCorrupt below marks it corrupted
            if (CFileMgr::Read(FileHandle, (char *)&slotData, sizeof(slotData)) != (int32)sizeof(slotData))
                memset(&slotData, 0, sizeof(slotData));
            if (strncmp((char *)slotData.m_MissionName, TopLineEmptyFile, sizeof(TopLineEmptyFile) - 1) != 0)
            {
                *CGenericGameStorage::GetSlotPC(SlotIndex) = SLOT_FILLED;
                memcpy(CGenericGameStorage::GetSlotFileNamePC(SlotIndex), slotData.m_MissionName,
                       SAVE_MISSION_NAME_LENGTH * sizeof(GxtChar));
                CGenericGameStorage::GetSlotFileNamePC(SlotIndex)[SAVE_MISSION_NAME_LENGTH] = 0;
            }
            CFileMgr::CloseFile(FileHandle);
        }

        if (CGenericGameStorage::GetSlot(SlotIndex) == SLOT_FILLED)
        {
            if (!CGenericGameStorage::CheckDataNotCorrupt(SlotIndex, FileToOpen))
            {
                // Android's text nests the Get call as the first argument, but the DWARF has this variable: cl evaluates
                // arguments right to left, and the original calls Get before any push
                TempCorruptedMessage = TheText.Get("FEC_SLC");
                CMessages::InsertNumberInString(TempCorruptedMessage, SlotIndex + 1, -1, -1, -1, -1, -1,
                                                CGenericGameStorage::GetSlotFileNamePC(SlotIndex));
            }
            else
            {
                // the original's own copy: it copies the 16-byte SYSTEMTIME into a frame slot of its own before the
                // switch (reading slotData's in place is 287 bytes off). PC-only code: the DWARF's body is Android's
                SYSTEMTIME SaveTime = slotData.m_SaveTime;
                switch (SaveTime.wMonth)
                {
                case 1:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH1"));
                    break;
                case 2:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH2"));
                    break;
                case 3:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH3"));
                    break;
                case 4:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH4"));
                    break;
                case 5:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH5"));
                    break;
                case 6:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH6"));
                    break;
                case 7:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH7"));
                    break;
                case 8:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH8"));
                    break;
                case 9:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH9"));
                    break;
                case 10:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH10"));
                    break;
                case 11:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH11"));
                    break;
                case 12:
                    MonthName = GxtCharToAsciiForSaveLoad(TheText.Get("MONTH12"));
                    break;
                }
                sprintf(SaveDateTime, "%02d %s %04d %02d:%02d:%02d", SaveTime.wDay, MonthName, SaveTime.wYear,
                        SaveTime.wHour, SaveTime.wMinute, SaveTime.wSecond);
                AsciiToGxtChar(SaveDateTime, CGenericGameStorage::ms_SlotSaveDate[SlotIndex]);
            }
        }
    }
}
