#include "all.h"
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void disk_init(struct Core *core)
{
	// init lazily in disk_prepare()
}

void disk_deinit(struct Core *core)
{
	struct DataManager *dataManager = &core->diskDrive->dataManager;
	if(dataManager->data)
	{
		free(dataManager->data);
		dataManager->data = NULL;
	}
	data_deinit(dataManager);
}

void disk_reset(struct Core *core)
{
	struct DataManager *dataManager = &core->diskDrive->dataManager;
	if(dataManager->data)
	{
		data_reset(dataManager);
	}
}

bool disk_prepare(struct Core *core)
{
	struct DataManager *dataManager = &core->diskDrive->dataManager;
	if(dataManager->data == NULL)
	{
		dataManager->data = calloc(DATA_SIZE, 1);
		if(!dataManager->data)
			exit(EXIT_FAILURE);

		data_init(dataManager);
	}
	return delegate_diskDriveWillAccess(core);
}

bool disk_saveFile(struct Core *core, int index, char *comment, int address, int length)
{
	if(!disk_prepare(core))
	{
		return false;
	}

	assert(address >= 0 && address + length <= sizeof(struct Machine));
	struct DataManager *dataManager = &core->diskDrive->dataManager;
	if(!data_canSetEntry(dataManager, index, length))
	{
		delegate_diskDriveIsFull(core);
	}
	else
	{
		uint8_t *source = &((uint8_t *)core->machine)[address];
		data_setEntry(dataManager, index, comment, source, length);

		delegate_diskDriveDidSave(core);
	}
	return true;
}

bool disk_loadFile(struct Core *core, int index, int address, int maxLength, int offset, bool *pokeFailed)
{
	if(!disk_prepare(core))
	{
		return false;
	}

	struct DataEntry *entry = &core->diskDrive->dataManager.entries[index];
	uint8_t *data = core->diskDrive->dataManager.data;

	// read file
	int start = entry->start + offset;
	int length = entry->length;
	if(maxLength > 0 && length > maxLength)
	{
		length = maxLength;
	}
	if(offset + length > entry->length)
	{
		length = entry->length - offset;
	}
	for(int i = 0; i < length; i++)
	{
		bool poke = machine_poke(core, address + i, data[i + start]);
		if(!poke)
		{
			*pokeFailed = true;
			return true;
		}
	}
	return true;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


const int bootIntroStateAddress = 0xA000;

// const char *bootIntroSourceCode = "VER$=\"" CORE_VERSION "\"\n\nGLOBAL JIN\n\nFONT 64\n\nENVELOPE
// 0,0,10,0,6\nENVELOPE 1,0,10,0,6\nENVELOPE 2,0,7,0,7\nENVELOPE 3,0,7,0,7\nLFO 0,5,4,0,0\nLFO 1,5,4,0,0\nVOLUME
// 0,15,%10\nVOLUME 1,15,%01\nVOLUME 2,15,%10\nVOLUME 3,15,%01\n\nSPRITE.A 0,(3,0,0,0,1)\nSPRITE.A
// 1,(0,0,0,0,1)\nSPRITE.A 2,(0,0,0,0,3)\nSPRITE.A 3,(1,0,0,0,0)\nSPRITE.A 4,(2,0,0,0,1)\n\nSPRITE 1,72,56,5\nSPRITE
// 2,64,56,1\n\nPAL 2\nCELL 0,15,39\nCELL 1,15,40\nCELL 2,15,41\nCELL 3,15,42\nCELL 4,15,43\nCELL 5,15,44\n\nTEXT
// 20-LEN(VER$),15,VER$\n\n\nDO\n SPRITE 3,76,40,7\n WAIT 30\n FOR Y=40 TO 56\n  SPRITE 3,76,Y,7\n  WAIT 2\n NEXT Y\n
// FOR I=1 TO 30\n  WAIT VBL\n  IF PEEK($A000)=1 THEN GOTO LOADING\n NEXT I\nLOOP\n\nLOADING:\nON VBL CALL JINGLE\nFOR
// Y=56 TO 49 STEP -1\n SPRITE 0,72,Y,37\n SPRITE 1,,Y,\n WAIT 4\nNEXT Y\nWAIT 60\n\nPOKE $A000,2\nDO\n N=N+1\n SPRITE
// 4,76,80,8+(N MOD 4)*2\n WAIT 10\nLOOP\n\nSUB JINGLE\n IF JIN=0 THEN\n  PLAY 0,52,0\n  PLAY 1,48,0\n ELSE IF JIN=15
// THEN\n  STOP\n  PLAY 2,50,1\n  PLAY 3,46,1\n ELSE IF JIN=30 THEN\n  ON VBL OFF\n END IF\n JIN=JIN+1\nEND
// SUB\n\n#1:MAIN PALETTES\n0A2A150030381500003F2F0F003F0A34\n003F2A15003F2A15003F2A15003F2A15\n\n#2:MAIN
// CHARACTERS\n00000000000000000000000000000000\n3F7FC0809CBEBEBE3F40BFFFFFFFFFFF\nFF80808080808080FFFFFFFFFFFFFFFF\nFF01010101010101FFFFFFFFFFFFFFFF\nFCFE0321210D6D61FC02FDDFFFFFFFFF\n7FFF809F9F9F9F9F7F80FFFFFFFFFFFF\nFEFF01F9F9F9F9F9FE01FFFFFFFFFFFF\n7EBDBDBDBD8181FF7EC3DBC3C3FFFFFF\n08090200C100204800412200C1002241\n00000000800000000000000080000000\n00412200C100224108482000C1000209\n00000000800000000000000080000000\n08482000C10002090849220000002249\n00000000800000000000000000000000\n084922000000224908090200C1002048\n00000000000000000000000080000000\n00000000000000000000000000000000\n9C8088948880403FFFFFFFFFFFFF7F3F\n80B6929B89B692FFFFC9FFE4FFC9FFFF\n01D9496D25D949FFFF27FF93FF27FFFF\n01011129110102FCFFFFFFFFFFFFFEFC\n9F9F9F80FFFF80FFFFFFFFFFFF80FFFF\nF9F9F901FFFF01FFFFFFFFFFFF01FFFF\n00000000000000000000000000000000\n08000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000800000000000000\n00000000000000000000000000000000\n08000000000000000800000000000000\n00000000000000000000000000000000\n08000000000000000800000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n0000000000000301000000000F0F0C0F\n000000000000C08000000000F0F030F0\n00004344444473000000434444447300\n000022A2AAB62200000022A2AAB62200\n0000E794E79497000000E794E7949700\n00009C201804B80000009C201804B800\n00004564544C450000004564544C4500\n000010A040A01000000010A040A01000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000F0F000000000000\n0000000000000000F0F0000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00000000000000000000000000000000\n00181818180018000000000000000000\n006C6C24000000000000000000000000\n00247E24247E24000000000000000000\n00083E380E3E08000000000000000000\n00626408102646000000000000000000\n001C34386E643A000000000000000000\n00181830000000000000000000000000\n00000408080804000000040808080400\n00001008080810000000100808081000\n000024187E1824000000000000000000\n000018187E1818000000000000000000\n00000000181830000000000000000000\n000000007E0000000000000000000000\n00000000000010000000000000001000\n00060C18306040000000000000000000\n00001C2222221C0000001C2222221C00\n0000380808083E000000380808083E00\n00003C021C203E0000003C021C203E00\n00003C021C023C0000003C021C023C00\n00002020283E080000002020283E0800\n00003E203C023C0000003E203C023C00\n00001C203C221C0000001C203C221C00\n00003E040810200000003E0408102000\n00001C221C221C0000001C221C221C00\n00001C221E023C0000001C221E023C00\n00000018001800000000000000000000\n00000018001830000000000000000000\n00000C1830180C000000000000000000\n0000007E007E00000000000000000000\n000030180C1830000000000000000000\n003C660C180018000000000000000000\n003C666E6E603C000000000000000000\n00183C667E6666000000000000000000\n007C667C66667C000000000000000000\n003C666060663C000000000000000000\n00786C66666C78000000000000000000\n007E607860607E000000000000000000\n007E6078606060000000000000000000\n003C606E66663C000000000000000000\n0066667E666666000000000000000000\n003C181818183C000000000000000000\n001E060606663C000000000000000000\n00666C78786C66000000000000000000\n0060606060607E000000000000000000\n0042667E7E6666000000000000000000\n0066767E6E6666000000000000000000\n003C666666663C000000000000000000\n007C667C606060000000000000000000\n003C66666A6C3E000000000000000000\n007C667C786C66000000000000000000\n003E603C06067C000000000000000000\n007E1818181818000000000000000000\n0066666666663C000000000000000000\n00666666663C18000000000000000000\n0066667E7E6642000000000000000000\n00663C183C6666000000000000000000\n0066663C181818000000000000000000\n007E0C1830607E000000000000000000\n003C303030303C000000000000000000\n006030180C0602000000000000000000\n003C0C0C0C0C3C000000000000000000\n00183C66000000000000000000000000\n0000000000007E000000000000000000\n";

const char *bootIntroSourceCode = "POKE $A000,2\nSTOP\n";
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#if SDL_SCALING
extern float rendererScale;
#endif

const char CoreInputKeyReturn = '\n';
const char CoreInputKeyBackspace = '\b';
const char CoreInputKeyRight = 17;
const char CoreInputKeyLeft = 18;
const char CoreInputKeyDown = 19;
const char CoreInputKeyUp = 20;
const char CoreInputKeyDelete = 127;

void core_handleInput(struct Core *core, struct CoreInput *input);

extern bool fake_shown, fake_safe;
extern int fake_width, fake_height, fake_left, fake_right, fake_top, fake_bottom;

void core_init(struct Core *core)
{
	memset(core, 0, sizeof(struct Core));

	core->machine = calloc(1, sizeof(struct Machine));
	if(!core->machine)
		exit(EXIT_FAILURE);

	core->machineInternals = calloc(1, sizeof(struct MachineInternals));
	if(!core->machineInternals)
		exit(EXIT_FAILURE);

	core->interpreter = calloc(1, sizeof(struct Interpreter));
	if(!core->interpreter)
		exit(EXIT_FAILURE);

	core->diskDrive = calloc(1, sizeof(struct DiskDrive));
	if(!core->diskDrive)
		exit(EXIT_FAILURE);

	core->overlay = calloc(1, sizeof(struct Overlay));
	if(!core->overlay)
		exit(EXIT_FAILURE);

	machine_init(core);
	itp_init(core);
	overlay_init(core);
	disk_init(core);
}

void core_deinit(struct Core *core)
{
	itp_deinit(core);
	disk_deinit(core);

	free(core->machine);
	core->machine = NULL;

	free(core->machineInternals);
	core->machineInternals = NULL;

	free(core->interpreter);
	core->interpreter = NULL;

	free(core->diskDrive);
	core->diskDrive = NULL;

	free(core->overlay);
	core->overlay = NULL;
}

void core_setDelegate(struct Core *core, struct CoreDelegate *delegate)
{
	core->delegate = delegate;
}

struct CoreError core_compileProgram(struct Core *core, const char *sourceCode, bool resetPersistent)
{
	core_endThumbnail(core);
	machine_reset(core, resetPersistent);
	overlay_reset(core);
	disk_reset(core);
	return itp_compileProgram(core, sourceCode);
}

bool core_startThumbnail(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->state == StateNoProgram || interpreter->state == StateEnd)
		return false;

	interpreter->thumbnail = true;
	interpreter->thumbnailPending = true;
	interpreter->debug = false;

	fake_shown = true;
	fake_width = ICON_WIDTH;
	fake_height = ICON_HEIGHT;
	fake_safe = true;
	fake_left = fake_top = fake_right = fake_bottom = 0;

	core->machine->ioRegisters.status.keyboardVisible = 0;
	core->machine->ioRegisters.keyboardHeight = 0;
	interpreter->simulatedKeyboardOn = false;

	overlay_clear(core);
	machine_suspendEnergySaving(core, 30);
	delegate_controlsDidChange(core);

	return true;
}

void core_endThumbnail(struct Core *core)
{
	core->interpreter->thumbnail = false;
	core->interpreter->thumbnailPending = false;
	fake_shown = false;
	fake_safe = false;
}

bool core_isThumbnailReady(struct Core *core)
{
	return core->interpreter->thumbnail && core->interpreter->state == StateEnd;
}

bool core_hasThumbnailHandler(struct Core *core)
{
	return core->interpreter->currentOnThumbnailToken != NULL;
}

void core_traceError(struct Core *core, struct CoreError error)
{
	core->interpreter->debug = false;
	struct TextLib *lib = &core->overlay->textLib;
	txtlib_printText(lib, err_getString(error.code));
	txtlib_printText(lib, "\n");
	if(error.code == ErrorVariableNotInitialized && error.symbolIndex >= 0)
	{
		char symbolName[SYMBOL_NAME_SIZE];
		sprintf(symbolName, "%s", core->interpreter->tokenizer.symbols[error.symbolIndex].name);
		txtlib_printText(lib, symbolName);
		txtlib_printText(lib, "\n");
	}
	if(error.sourcePosition >= 0 && core->interpreter->sourceCode)
	{
		int number = lineNumber(core->interpreter->sourceCode, error.sourcePosition);
		char lineNumberText[30];
		sprintf(lineNumberText, "IN LINE %d:\n", number);
		txtlib_printText(lib, lineNumberText);

		const char *line = lineString(core->interpreter->sourceCode, error.sourcePosition);
		if(line)
		{
			txtlib_printText(lib, line);
			txtlib_printText(lib, "\n");
			free((void *)line);
		}

		txtlib_printText(lib, "trace:\n");
		char name[SYMBOL_NAME_SIZE];
		for(int i = 0; i < core->interpreter->numLabelStackItems; ++i)
		{
			lab_getStackItemName(core->interpreter, &core->interpreter->labelStackItems[i], name, sizeof(name));
			txtlib_printText(lib, "  ");
			txtlib_printText(lib, name);
			txtlib_printText(lib, "\n");
		}
	}
}

void core_willRunProgram(struct Core *core, long secondsSincePowerOn)
{
	runStartupSequence(core);
	core->interpreter->timer = (float)(secondsSincePowerOn * 60 % TIMER_WRAP_VALUE);
	machine_suspendEnergySaving(core, 30);
	delegate_controlsDidChange(core);
}

void core_update(struct Core *core, struct CoreInput *input)
{
	core_handleInput(core, input);

	if(core->interpreter->thumbnail)
	{
		if(core->interpreter->thumbnailPending)
		{
			core->interpreter->thumbnailPending = false;
			itp_runInterrupt(core, InterruptTypeThumbnail);
			itp_endProgram(core);
		}
		audio_bufferRegisters(core);
		return;
	}

	overlay_updateLayout(core, input);
	itp_runInterrupt(core, InterruptTypeVBL);
	prtclib_interrupt(core, &core->interpreter->particlesLib);
	itp_runProgram(core);
	prtclib_update(core, &core->interpreter->particlesLib);
	itp_didFinishVBL(core);
	overlay_draw(core, true);
	audio_bufferRegisters(core);
}

void core_handleInput(struct Core *core, struct CoreInput *input)
{
	struct IORegisters *ioRegisters = &core->machine->ioRegisters;
	// union IOAttributes ioAttr = ioRegisters->attr;

	bool processedOtherInput = false;

	if(input->key != 0)
	{
		// if (ioRegisters->status.keyboardEnabled)
		// if (ioAttr.keyboardEnabled)
		// {
		char key = input->key;
		if((key >= 32 && key < 127) || key == CoreInputKeyBackspace || key == CoreInputKeyReturn ||
		   key == CoreInputKeyDown || key == CoreInputKeyUp || key == CoreInputKeyRight || key == CoreInputKeyLeft ||
		   key == CoreInputKeyDelete)
		{
			if(!core->interpreter->thumbnail)
				ioRegisters->key = key;
		}
		// }
		input->key = 0;
		machine_suspendEnergySaving(core, 2);
	}

	if(input->touch)
	{
		{
			ioRegisters->status.touch = 1;
			float x = input->touchX;
			float y = input->touchY;
			if(core->interpreter->compat)
			{
				// same offsets the video chip uses to place the compatibility area
				int offX, offY;
				video_getCompatOffset(core, &offX, &offY);
				x -= offX;
				y -= offY;
			}
			ioRegisters->touchX = x;
			ioRegisters->touchY = y;
		}
		machine_suspendEnergySaving(core, 2);
	}
	else
	{
		ioRegisters->status.touch = 0;
	}

	// Gesture detection
	ioRegisters->status.touchChange = 0;
	ioRegisters->status.touchTap = 0;
	if(input->touch)
	{
		if(!core->machineInternals->hasDrag)
		{
			float dx = input->touchX - ioRegisters->pressedX;
			float dy = input->touchY - ioRegisters->pressedY;
			core->machineInternals->hasDrag = sqrtf(powf(dx, 2) + powf(dy, 2)) >= 11.f;
			if(core->machineInternals->hasDrag)
			{
				core->machineInternals->longEnabled = false;
				ioRegisters->status.touchLong = 0;
			}
		}
		if(!core->machineInternals->gesturePressed)
		{
			// just pressed
			core->machineInternals->gesturePressed = true;
			core->machineInternals->gestureLonged = false;
			core->machineInternals->gestureDragged = false;
			core->machineInternals->hasDrag = false;
			core->machineInternals->longEnabled = true;
			core->machineInternals->gesturePressedTimer = core->interpreter->timer;
			ioRegisters->pressedX = input->touchX;
			ioRegisters->pressedY = input->touchY;
			ioRegisters->status.touchTap = 0;
			ioRegisters->status.touchDrag = 0;
			ioRegisters->status.touchLong = 0;
			ioRegisters->status.touchChange = 1;
		}
		else if(!core->machineInternals->gestureLonged
		        // && core->machineInternals->gesturePressedTimer > 0
			&& !core->machineInternals->hasDrag && core->machineInternals->longEnabled &&
			core->interpreter->timer - core->machineInternals->gesturePressedTimer > 32)
		{
			// just longed
			core->machineInternals->gestureLonged = true;
			// core->machineInternals->gesturePressedTimer = 0;
			ioRegisters->status.touchLong = 1;
			ioRegisters->status.touchChange = 1;
		}
		else if(!core->machineInternals->gestureDragged && core->machineInternals->gesturePressedTimer > 0 &&
			(core->interpreter->timer - core->machineInternals->gesturePressedTimer > 12 ||
			 core->machineInternals->hasDrag))
		{
			// just dragged
			core->machineInternals->gestureDragged = true;
			// core->machineInternals->gesturePressedTimer = 0;
			ioRegisters->status.touchDrag = 1;
			ioRegisters->status.touchChange = 1;
		}
	}
	else
	{
		if(core->machineInternals->gesturePressed)
		{
			if(!core->machineInternals->gestureDragged &&
			   core->interpreter->timer - core->machineInternals->gesturePressedTimer <= 12)
			{
				// just tapped
				core->machineInternals->gesturePressed = false;
				// core->machineInternals->gestureLonged = false;
				// core->machineInternals->gestureDragged = false;
				// core->machineInternals->hasDrag = false;
				core->machineInternals->gesturePressedTimer = 0;
				ioRegisters->status.touchTap = 1;
				ioRegisters->status.touchDrag = 0;
				ioRegisters->status.touchLong = 0;
				ioRegisters->status.touchChange = 1;
			}
			else
			{
				// just released
				core->machineInternals->gesturePressed = false;
				core->machineInternals->gestureLonged = false;
				core->machineInternals->gestureDragged = false;
				core->machineInternals->hasDrag = false;
				core->machineInternals->gesturePressedTimer = 0;
				ioRegisters->status.touchTap = 0;
				ioRegisters->status.touchDrag = 0;
				ioRegisters->status.touchLong = 0;
				ioRegisters->status.touchChange = 1;
			}
		}
	}

	ioRegisters->shown.width = input->width;
	ioRegisters->shown.height = input->height;

	ioRegisters->safe.right = input->right;
	ioRegisters->safe.top = input->top;
	ioRegisters->safe.left = input->left;
	ioRegisters->safe.bottom = input->bottom;

	if(input->pause)
	{
		if(core->interpreter->state == StatePaused)
		{
			core->interpreter->state = StateEvaluate;
			overlay_updateState(core);
			processedOtherInput = true;
		}
		// else if (!core->machine->ioRegisters.status.keyboardEnabled)
		// {
		// 	// else if (!ioAttr.keyboardEnabled) {
		// 	ioRegisters->status.pause = 1;
		// }
		input->pause = false;
	}

	input->out_hasUsedInput = processedOtherInput || ioRegisters->key || ioRegisters->status.value;
	// || ioRegisters->gamepads[0].value || ioRegisters->gamepads[1].value;

	if(!core->interpreter->thumbnail)
	{
		if(input->keyboardChange > 0)
		{
			ioRegisters->status.keyboardVisible = true;
			ioRegisters->keyboardHeight = input->keyboardHeight;
		}
		else if(input->keyboardChange < 0)
		{
			ioRegisters->status.keyboardVisible = false;
			ioRegisters->keyboardHeight = input->keyboardHeight;
		}
	}
}

void core_willSuspendProgram(struct Core *core)
{
	if(core->machineInternals->hasChangedPersistent)
	{
		delegate_persistentRamDidChange(core, core->machine->persistentRam, PERSISTENT_RAM_SIZE);
		core->machineInternals->hasChangedPersistent = false;
	}
}

void core_setDebug(struct Core *core, bool enabled)
{
	core->interpreter->debug = enabled;
	if(!enabled)
		overlay_clear(core);
	overlay_updateState(core);
}

bool core_getDebug(struct Core *core)
{
	return core->interpreter->debug;
}

bool core_isKeyboardEnabled(struct Core *core)
{
	return core->machine->ioRegisters.status.keyboardVisible;
}

void core_setKeyboardEnabled(struct Core *core, bool enabled)
{
	core->machine->ioRegisters.status.keyboardVisible = enabled;
}

void core_setKeyboardHeight(struct Core *core, int height)
{
#if SDL_SCALING
	core->machine->ioRegisters.keyboardHeight = (int)((float)height / rendererScale);
#else
	core->machine->ioRegisters.keyboardHeight = height;
#endif
}

void core_orientationChanged(struct Core *core)
{
	overlay_clear(core);
	overlay_updateState(core);
}

bool core_shouldRender(struct Core *core)
{
	enum State state = core->interpreter->state;
	bool shouldRender = (!core->machineInternals->isEnergySaving && state != StateEnd && state != StateNoProgram) ||
		core->machineInternals->energySavingTimer > 0 || core->machineInternals->energySavingTimer % 20 == 0;

	core->machineInternals->energySavingTimer--;
	return shouldRender;
}

void core_diskLoaded(struct Core *core)
{
	core->interpreter->state = StateEvaluate;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdio.h>

void delegate_interpreterDidFail(struct Core *core, struct CoreError coreError)
{
	if(core->delegate->interpreterDidFail)
	{
		core->delegate->interpreterDidFail(core->delegate->context, coreError);
	}
}

bool delegate_diskDriveWillAccess(struct Core *core)
{
	if(core->delegate->diskDriveWillAccess)
	{
		return core->delegate->diskDriveWillAccess(core->delegate->context, &core->diskDrive->dataManager);
	}
	return true;
}

void delegate_diskDriveDidSave(struct Core *core)
{
	if(core->delegate->diskDriveDidSave)
	{
		core->delegate->diskDriveDidSave(core->delegate->context, &core->diskDrive->dataManager);
	}
}

void delegate_diskDriveIsFull(struct Core *core)
{
	if(core->delegate->diskDriveIsFull)
	{
		core->delegate->diskDriveIsFull(core->delegate->context, &core->diskDrive->dataManager);
	}
}

void delegate_controlsDidChange(struct Core *core)
{
	if(core->delegate->controlsDidChange)
	{
		struct ControlsInfo info;
		if(core->machine->ioRegisters.status.keyboardVisible)
		{
			info.keyboardMode = KeyboardModeOn;
		}
		else
		{
			info.keyboardMode = KeyboardModeOff;
		}
		info.isAudioEnabled = core->machineInternals->audioInternals.audioEnabled;
		info.hapticMode = core->machine->ioRegisters.haptic;
		info.isCompatMode = core->interpreter->compat;
		info.isPortraitLocked = core->interpreter->lockPortrait;
		core->machine->ioRegisters.haptic = 0;
		core->delegate->controlsDidChange(core->delegate->context, info);
	}
}

void delegate_persistentRamWillAccess(struct Core *core, uint8_t *destination, int size)
{
	if(core->delegate->persistentRamWillAccess)
	{
		core->delegate->persistentRamWillAccess(core->delegate->context, destination, size);
	}
}

void delegate_persistentRamDidChange(struct Core *core, uint8_t *data, int size)
{
	if(core->delegate->persistentRamDidChange)
	{
		core->delegate->persistentRamDidChange(core->delegate->context, data, size);
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdlib.h>
#include <string.h>

void stats_init(struct Stats *stats)
{
	memset(stats, 0, sizeof(struct Stats));

	stats->tokenizer = calloc(1, sizeof(struct Tokenizer));
	if(!stats->tokenizer)
		exit(EXIT_FAILURE);

	stats->romDataManager = calloc(1, sizeof(struct DataManager));
	if(!stats->romDataManager)
		exit(EXIT_FAILURE);

	stats->romDataManager->data = calloc(1, DATA_SIZE);
	if(!stats->romDataManager->data)
		exit(EXIT_FAILURE);
}

void stats_deinit(struct Stats *stats)
{
	free(stats->romDataManager->data);
	stats->romDataManager->data = NULL;

	free(stats->tokenizer);
	stats->tokenizer = NULL;

	free(stats->romDataManager);
	stats->romDataManager = NULL;
}

struct CoreError stats_update(struct Stats *stats, const char *sourceCode)
{
	stats->numTokens = 0;
	stats->romSize = 0;

	struct CoreError error = err_noCoreError();

	error = tok_tokenizeUppercaseProgram(stats->tokenizer, sourceCode);
	if(error.code != ErrorNone)
	{
		goto cleanup;
	}

	stats->numTokens = stats->tokenizer->numTokens;

	struct DataManager *romDataManager = stats->romDataManager;
	// error = data_uppercaseImport(romDataManager, upperCaseSourceCode, false);
	error = data_uppercaseImport(romDataManager, sourceCode, false);
	if(error.code != ErrorNone)
	{
		goto cleanup;
	}

	stats->romSize = data_currentSize(stats->romDataManager);

	// add default characters if ROM entry 0 is unused
	struct DataEntry *entry0 = &romDataManager->entries[0];
	if(entry0->length == 0 && (DATA_SIZE - data_currentSize(romDataManager)) >= 1024)
	{
		stats->romSize += 1024;
	}

cleanup:
	tok_freeTokens(stats->tokenizer);
	// if (upperCaseSourceCode)
	// {
	//     free((void *)upperCaseSourceCode);
	// }

	return error;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define SYNTAX_INITIAL_CAPACITY 1024

static int scanIdentifierLength(const char *sourceCode, int start)
{
	int i = start;
	while(sourceCode[i] && strchr(CharSetAlphaNum, uppercaseChar(sourceCode[i])))
	{
		i++;
	}
	if(sourceCode[i] == '$')
	{
		i++;
	}
	return i - start;
}

static int scanNumberLength(const char *sourceCode, int start)
{
	int i = start;
	if(sourceCode[i] == '$')
	{
		i++;
		while(sourceCode[i] && strchr(CharSetHex, uppercaseChar(sourceCode[i])))
		{
			i++;
		}
	}
	else if(sourceCode[i] == '%')
	{
		i++;
		while(sourceCode[i] == '0' || sourceCode[i] == '1')
		{
			i++;
		}
	}
	else
	{
		int afterDot = 0;
		while(sourceCode[i])
		{
			if(strchr(CharSetDigits, sourceCode[i]))
			{
				i++;
			}
			else if(sourceCode[i] == '.' && afterDot == 0)
			{
				afterDot = 1;
				i++;
			}
			else
			{
				break;
			}
		}
	}
	return i - start;
}

static int scanStringLength(const char *sourceCode, int start)
{
	int i = start + 1; // opening quote
	while(sourceCode[i] && sourceCode[i] != '"' && sourceCode[i] != '\n' && sourceCode[i] != '\r')
	{
		i++;
	}
	if(sourceCode[i] == '"')
	{
		i++;
	}
	return i - start;
}

static int scanCommentLength(const char *sourceCode, int start)
{
	int i = start;
	while(sourceCode[i] && sourceCode[i] != '\n' && sourceCode[i] != '\r')
	{
		i++;
	}
	return i - start;
}

static bool addSpan(struct Syntax *syntax, int start, int length, enum SyntaxKind kind, bool isDeclaration)
{
	if(length <= 0)
	{
		return true;
	}
	if(syntax->numSpans >= syntax->capacity)
	{
		int capacity = syntax->capacity ? syntax->capacity * 2 : SYNTAX_INITIAL_CAPACITY;
		struct SyntaxSpan *spans = realloc(syntax->spans, capacity * sizeof(struct SyntaxSpan));
		if(!spans)
		{
			return false;
		}
		syntax->spans = spans;
		syntax->capacity = capacity;
	}
	struct SyntaxSpan *span = &syntax->spans[syntax->numSpans++];
	span->start = start;
	span->length = length;
	span->kind = kind;
	span->isDeclaration = isDeclaration;
	return true;
}

void syntax_init(struct Syntax *syntax)
{
	memset(syntax, 0, sizeof(struct Syntax));

	syntax->tokenizer = calloc(1, sizeof(struct Tokenizer));
	if(!syntax->tokenizer)
		exit(EXIT_FAILURE);
}

void syntax_deinit(struct Syntax *syntax)
{
	free(syntax->tokenizer);
	syntax->tokenizer = NULL;

	free(syntax->spans);
	syntax->spans = NULL;
	syntax->numSpans = 0;
	syntax->capacity = 0;
}

// After GOTO/GOSUB/RESTORE the following identifiers name labels, and ON x GOTO takes a comma separated list of them. These track how far into such a list we are; anything else ends it.
enum LabelListState
{
	LabelListNone,
	LabelListExpectLabel,
	LabelListExpectComma,
};

struct CoreError syntax_update(struct Syntax *syntax, const char *sourceCode)
{
	syntax->numSpans = 0;

	struct Tokenizer *tokenizer = syntax->tokenizer;
	struct CoreError error = tok_tokenizeProgram(tokenizer, sourceCode);

	enum LabelListState labelList = LabelListNone;

	for(int i = 0; i < tokenizer->numTokens; i++)
	{
		struct Token *token = &tokenizer->tokens[i];
		enum TokenType type = token->type;
		int start = token->sourcePosition;
		enum TokenType previousType = (i > 0) ? tokenizer->tokens[i - 1].type : TokenUndefined;

		switch(type)
		{
		case TokenString:
			addSpan(syntax, start, scanStringLength(sourceCode, start), SyntaxString, false);
			labelList = LabelListNone;
			break;

		case TokenFloat:
			addSpan(syntax, start, scanNumberLength(sourceCode, start), SyntaxNumber, false);
			labelList = LabelListNone;
			break;

		case TokenApostrophe:
			addSpan(syntax, start, scanCommentLength(sourceCode, start), SyntaxComment, false);
			labelList = LabelListNone;
			break;

		case TokenLabel:
			// The tokenizer consumed the ':' too, but colour the identifier only.
			addSpan(syntax, start, scanIdentifierLength(sourceCode, start), SyntaxLabel, true);
			labelList = LabelListNone;
			break;

		case TokenComma:
			labelList = (labelList == LabelListExpectComma) ? LabelListExpectLabel : LabelListNone;
			break;

		case TokenEol:
			// '\n', '\r' and also ':' either way the statement is over.
			labelList = LabelListNone;
			break;

		case TokenIdentifier:
		case TokenStringIdentifier:
		{
			int length = scanIdentifierLength(sourceCode, start);
			if(labelList == LabelListExpectLabel && type == TokenIdentifier
			   && tok_getJumpLabel(tokenizer, token->symbolIndex))
			{
				addSpan(syntax, start, length, SyntaxLabel, false);
				labelList = LabelListExpectComma;
			}
			else
			{
				if(previousType == TokenSUB
				   || (previousType == TokenCALL && tok_getSub(tokenizer, token->symbolIndex)))
				{
					addSpan(syntax, start, length, SyntaxSub, previousType == TokenSUB);
				}
				labelList = LabelListNone;
			}
			break;
		}

		default:
		{
			// Everything else is a keyword or an operator.
			const char *keyword = TokenStrings[type];
			if(keyword && strchr(CharSetAlphaNum, keyword[0]))
			{
				addSpan(syntax, start, (int)strlen(keyword), SyntaxKeyword, false);
			}
			labelList = (type == TokenGOTO || type == TokenGOSUB || type == TokenRESTORE)
				? LabelListExpectLabel
				: LabelListNone;
			break;
		}
		}
	}

	// Releases the token strings and zeroes the tokenizer for the next call.
	// Must run on the error path too, or every failed keystroke leaks them.
	tok_freeTokens(tokenizer);

	return error;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>
#include <stdlib.h>
#include <string.h>

int data_calcOutputSize(struct DataManager *manager);

void data_init(struct DataManager *manager)
{
	data_reset(manager);
}

void data_deinit(struct DataManager *manager)
{
	assert(manager);

	if(manager->diskSourceCode)
	{
		free((void *)manager->diskSourceCode);
		manager->diskSourceCode = NULL;
	}
}

void data_reset(struct DataManager *manager)
{
	memset(manager->entries, 0, sizeof(struct DataEntry) * MAX_ENTRIES);

	strcpy(manager->entries[1].comment, "MAIN PALETTES");
	strcpy(manager->entries[2].comment, "MAIN CHARACTERS");
	strcpy(manager->entries[3].comment, "MAIN BG");
	strcpy(manager->entries[15].comment, "MAIN SOUND");

	if(manager->diskSourceCode)
	{
		free((void *)manager->diskSourceCode);
		manager->diskSourceCode = NULL;
	}
}

struct CoreError data_import(struct DataManager *manager, const char *input, bool keepSourceCode)
{
	assert(manager);
	assert(input);

	return data_uppercaseImport(manager, input, keepSourceCode);
}

struct CoreError data_uppercaseImport(struct DataManager *manager, const char *input, bool keepSourceCode)
{
	assert(manager);
	assert(input);

	data_reset(manager);

	const char *character = input;
	uint8_t *currentDataByte = manager->data;
	uint8_t *endDataByte = &manager->data[DATA_SIZE];

	// skip stuff before
	const char *prevChar = NULL;
	while(*character && !(*character == '#' && (!prevChar || *prevChar == '\n')))
	{
		prevChar = character;
		character++;
	}

	if(keepSourceCode)
	{
		size_t length = (size_t)(character - input);

		char *diskSourceCode = malloc(length + 1);
		if(!diskSourceCode)
			exit(EXIT_FAILURE);

		stringConvertCopy(diskSourceCode, input, length);
		manager->diskSourceCode = diskSourceCode;
	}

	while(*character)
	{
		if(*character == '#')
		{
			character++;

			// entry index
			int entryIndex = 0;
			while(*character)
			{
				if(strchr(CharSetDigits, *character))
				{
					int digit = (int)*character - (int)'0';
					entryIndex *= 10;
					entryIndex += digit;
					character++;
				}
				else
				{
					break;
				}
			}
			if(*character != ':')
				return err_makeCoreError(ErrorUnexpectedCharacter, (int)(character - input), -1);
			character++;

			if(entryIndex >= MAX_ENTRIES)
				return err_makeCoreError(ErrorIndexOutOfBounds, (int)(character - input), -1);

			struct DataEntry *entry = &manager->entries[entryIndex];
			if(entry->length > 0)
				return err_makeCoreError(ErrorIndexAlreadyDefined, (int)(character - input), -1);

			// file comment
			const char *comment = character;
			do
			{
				character++;
			} while(*character && *character != '\n' && *character != '\r');
			size_t commentLen = (character - comment);
			if(commentLen >= ENTRY_COMMENT_SIZE)
				commentLen = ENTRY_COMMENT_SIZE - 1;
			memset(entry->comment, 0, ENTRY_COMMENT_SIZE);
			strncpy(entry->comment, comment, commentLen);

			// binary data
			uint8_t *startByte = currentDataByte;
			bool shift = true;
			int value = 0;
			while(*character && *character != '#')
			{
				char *spos = strchr(CharSetHex, uppercaseChar(*character));
				if(spos)
				{
					int digit = (int)(spos - CharSetHex);
					if(shift)
					{
						value = digit << 4;
					}
					else
					{
						value |= digit;
						if(currentDataByte >= endDataByte)
							return err_makeCoreError(ErrorRomIsFull, (int)(character - input), -1);
						*currentDataByte = value;
						++currentDataByte;
					}
					shift = !shift;
				}
				else if(*character != ' ' && *character != '\t' && *character != '\n' && *character != '\r')
				{
					return err_makeCoreError(ErrorUnexpectedCharacter, (int)(character - input), -1);
				}
				character++;
			}
			if(!shift)
				return err_makeCoreError(ErrorSyntax, (int)(character - input), -1); // incomplete hex value

			int start = (int)(startByte - manager->data);
			int length = (int)(currentDataByte - startByte);
			entry->start = start;
			entry->length = length;

			for(int i = entryIndex + 1; i < MAX_ENTRIES; i++)
			{
				manager->entries[i].start = entry->start + entry->length;
			}
		}
		else if(*character == ' ' || *character == '\t' || *character == '\n' || *character == '\r')
		{
			character++;
		}
		else
		{
			return err_makeCoreError(ErrorUnexpectedCharacter, (int)(character - input), -1);
		}
	}
	return err_noCoreError();
}

char *data_export(struct DataManager *manager)
{
	assert(manager);

	size_t outputSize = data_calcOutputSize(manager);
	if(outputSize > 0)
	{
		char *output = malloc(outputSize);
		if(output)
		{
			char *current = output;

			if(manager->diskSourceCode)
			{
				size_t len = strlen(manager->diskSourceCode);
				if(len > 0)
				{
					strcpy(current, manager->diskSourceCode);
					char endChar = current[len - 1];
					current += len;
					if(endChar != '\n')
					{
						// add new line after end of program
						current[0] = '\n';
						current++;
					}
				}
			}

			for(int i = 0; i < MAX_ENTRIES; i++)
			{
				struct DataEntry *entry = &manager->entries[i];
				if(entry->length > 0)
				{
					sprintf(current, "#%d:%s\n", i, entry->comment);
					current += strlen(current);
					int valuesInLine = 0;
					int pos = 0;
					uint8_t *entryData = &manager->data[entry->start];
					while(pos < entry->length)
					{
						sprintf(current, "%02X", entryData[pos]);
						current += strlen(current);
						pos++;
						valuesInLine++;
						if(pos == entry->length)
						{
							sprintf(current, "\n\n");
						}
						else if(valuesInLine == 16)
						{
							sprintf(current, "\n");
							valuesInLine = 0;
						}
						current += strlen(current);
					}
				}
			}
		}
		return output;
	}
	return NULL;
}

int data_calcOutputSize(struct DataManager *manager)
{
	int size = 0;
	for(int i = 0; i < MAX_ENTRIES; i++)
	{
		struct DataEntry *entry = &manager->entries[i];
		if(entry->length > 0)
		{
			size += (i >= 10 ? 4 : 3) + strlen(entry->comment) + 1; // #10:comment\n
			size += entry->length * 2; // 2x hex letters
			size += entry->length / 16 + 1; // new line every 16 values
			size += 1; // new line
		}
	}
	if(manager->diskSourceCode)
	{
		size += strlen(manager->diskSourceCode) + 1; // possible new line between program and data
	}
	size += 1; // 0-byte
	return size;
}

int data_currentSize(struct DataManager *manager)
{
	int size = 0;
	for(int i = 0; i < MAX_ENTRIES; i++)
	{
		size += manager->entries[i].length;
	}
	return size;
}

bool data_canSetEntry(struct DataManager *manager, int index, int length)
{
	int size = 0;
	for(int i = 0; i < MAX_ENTRIES; i++)
	{
		if(i != index)
		{
			size += manager->entries[i].length;
		}
	}
	return size + length <= DATA_SIZE;
}

void data_setEntry(struct DataManager *manager, int index, const char *comment, uint8_t *source, int length)
{
	struct DataEntry *entry = &manager->entries[index];
	uint8_t *data = manager->data;

	// move data of higher entries
	int nextStart = entry->start + length;
	assert(nextStart <= DATA_SIZE);

	if(length > entry->length) // new entry is bigger
	{
		int diff = length - entry->length;
		for(int i = DATA_SIZE - 1; i >= nextStart; i--)
		{
			data[i] = data[i - diff];
		}
	}
	else if(length < entry->length) // new entry is smaller
	{
		int diff = entry->length - length;
		for(int i = nextStart; i < DATA_SIZE - diff; i++)
		{
			data[i] = data[i + diff];
		}
		for(int i = DATA_SIZE - diff; i < DATA_SIZE; i++)
		{
			data[i] = 0;
		}
	}

	// write new entry
	strncpy(entry->comment, comment, ENTRY_COMMENT_SIZE);
	entry->comment[ENTRY_COMMENT_SIZE - 1] = 0;
	entry->length = length;
	int start = entry->start;
	for(int i = 0; i < length; i++)
	{
		data[i + start] = source[i];
	}

	// move entry positions
	for(int i = index + 1; i < MAX_ENTRIES; i++)
	{
		struct DataEntry *thisEntry = &manager->entries[i];
		struct DataEntry *prevEntry = &manager->entries[i - 1];
		thisEntry->start = prevEntry->start + prevEntry->length;
	}
}
/*
 * robust glob pattern matcher
 * ozan s. yigit/dec 1994
 * public domain
 *
 * glob patterns:
 *	*	matches zero or more characters
 *	?	matches any single character
 *	[set]	matches any character in the set
 *	[^set]	matches any character NOT in the set
 *		where a set is a group of characters or ranges. a range
 *		is written as two characters seperated with a hyphen: a-z denotes
 *		all characters between a to z inclusive.
 *	[-set]	set matches a literal hypen and any character in the set
 *	[]set]	matches a literal close bracket and any character in the set
 *
 *	char	matches itself except where char is '*' or '?' or '['
 *	\char	matches char, including any pattern character
 *
 * examples:
 *	a*c		ac abc abbc ...
 *	a?c		acc abc aXc ...
 *	a[a-z]c		aac abc acc ...
 *	a[-a-z]c	a-c aac abc ...
 *
 * $Log: not supported by cvs2svn $
 * Revision 1.4sl  2007/06/18  12:47:00  ct
 * Rename globmatch to sl_globmatch for integration into libslink.
 *
 * Revision 1.4  2004/12/26  12:38:00  ct
 * Changed function name (amatch -> globmatch), variables and
 * formatting for clarity.  Also add matching header globmatch.h.
 *
 * Revision 1.3  1995/09/14  23:24:23  oz
 * removed boring test/main code.
 *
 * Revision 1.2  94/12/11  10:38:15  oz
 * charset code fixed. it is now robust and interprets all
 * variations of charset [i think] correctly, including [z-a] etc.
 *
 * Revision 1.1  94/12/08  12:45:23  oz
 * Initial revision
 */


#define SL_GLOBMATCH_TRUE 1
#define SL_GLOBMATCH_FALSE 0

/******************************************************************/ /**
 * @brief Check if a string matches a globbing
 * pattern.
 *
 * @param string  The string to check.
 * @param pattern The globbing pattern to match.
 *
 * @returns 0 if string does not match pattern and
 * non-zero otherwise.
 **********************************************************************/
int sl_globmatch(char *string, char *pattern)
{
	int negate;
	int match;
	int c;

	while(*pattern)
	{
		if(!*string && *pattern != '*')
			return SL_GLOBMATCH_FALSE;

		switch(c = *pattern++)
		{

		case '*':
			while(*pattern == '*')
				pattern++;

			if(!*pattern)
				return SL_GLOBMATCH_TRUE;

			if(*pattern != '?' && *pattern != '[' && *pattern != '\\')
				while(*string && *pattern != *string)
					string++;

			while(*string)
			{
				if(sl_globmatch(string, pattern))
					return SL_GLOBMATCH_TRUE;
				string++;
			}
			return SL_GLOBMATCH_FALSE;

		case '?':
			if(*string)
				break;
			return SL_GLOBMATCH_FALSE;

		/* set specification is inclusive, that is [a-z] is a, z and
		 * everything in between. this means [z-a] may be interpreted
		 * as a set that contains z, a and nothing in between.
		 */
		case '[':
			if(*pattern != SL_GLOBMATCH_NEGATE)
				negate = SL_GLOBMATCH_FALSE;
			else
			{
				negate = SL_GLOBMATCH_TRUE;
				pattern++;
			}

			match = SL_GLOBMATCH_FALSE;

			while(!match && (c = *pattern++))
			{
				if(!*pattern)
					return SL_GLOBMATCH_FALSE;

				if(*pattern == '-') /* c-c */
				{
					if(!*++pattern)
						return SL_GLOBMATCH_FALSE;
					if(*pattern != ']')
					{
						if(*string == c || *string == *pattern || (*string > c && *string < *pattern))
							match = SL_GLOBMATCH_TRUE;
					}
					else
					{ /* c-] */
						if(*string >= c)
							match = SL_GLOBMATCH_TRUE;
						break;
					}
				}
				else /* cc or c] */
				{
					if(c == *string)
						match = SL_GLOBMATCH_TRUE;
					if(*pattern != ']')
					{
						if(*pattern == *string)
							match = SL_GLOBMATCH_TRUE;
					}
					else
						break;
				}
			}

			if(negate == match)
				return SL_GLOBMATCH_FALSE;

			/*
			 * if there is a match, skip past the charset and continue on
			 */
			while(*pattern && *pattern != ']')
				pattern++;
			if(!*pattern++) /* oops! */
				return SL_GLOBMATCH_FALSE;
			break;

		case '\\':
			if(*pattern)
				c = *pattern++;
			break;

		default:
			if(c != *string)
				return SL_GLOBMATCH_FALSE;
			break;
		}

		string++;
	}

	return !*string;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


const char *CharSetDigits = "0123456789";
const char *CharSetLetters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ_";
const char *CharSetAlphaNum = "ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789";
const char *CharSetHex = "0123456789ABCDEF";
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


enum ErrorCode cmd_SOUND(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SOUND
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_VOICES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// wave value
	struct TypedValue waveValue = itp_evaluateOptionalNumericExpression(core, 0, 3);
	if(waveValue.type == ValueTypeError)
		return waveValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// pulse width value
	struct TypedValue pwValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(pwValue.type == ValueTypeError)
		return pwValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// length value
	struct TypedValue lenValue = itp_evaluateOptionalNumericExpression(core, 0, 255);
	if(lenValue.type == ValueTypeError)
		return lenValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int n = nValue.v.floatValue;
		struct Voice *voice = &core->machine->audioRegisters.voices[n];
		if(waveValue.type != ValueTypeNull)
		{
			voice->attr.wave = waveValue.v.floatValue;
		}
		if(pwValue.type != ValueTypeNull)
		{
			voice->attr.pulseWidth = pwValue.v.floatValue;
		}
		if(lenValue.type != ValueTypeNull)
		{
			int len = lenValue.v.floatValue;
			voice->length = len;
			voice->attr.timeout = (len > 0) ? 1 : 0;
		}
	}

	return itp_endOfCommand(interpreter);
}

// enum ErrorCode cmd_SOUND_COPY(struct Core *core)
//{
//     struct Interpreter *interpreter = core->interpreter;
//
//     // SOUND COPY
//     ++interpreter->pc;
//     ++interpreter->pc;
//
//     // sound value
//     struct TypedValue sValue = itp_evaluateNumericExpression(core, 0, 15);
//     if (sValue.type == ValueTypeError) return sValue.v.errorCode;
//
//     // TO
//     if (interpreter->pc->type != TokenTO) return ErrorSyntax;
//     ++interpreter->pc;
//
//     // voice value
//     struct TypedValue vValue = itp_evaluateNumericExpression(core, 0, NUM_VOICES - 1);
//     if (vValue.type == ValueTypeError) return vValue.v.errorCode;
//
//     if (interpreter->pass == PassRun)
//     {
//         audlib_copySound(&interpreter->audioLib, interpreter->audioLib.sourceAddress, sValue.v.floatValue,
//         vValue.v.floatValue);
//     }
//
//     return itp_endOfCommand(interpreter);
// }

enum ErrorCode cmd_VOLUME(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// VOLUME
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_VOICES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// volume value
	struct TypedValue volValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(volValue.type == ValueTypeError)
		return volValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// mix value
	struct TypedValue mixValue = itp_evaluateOptionalNumericExpression(core, 0, 3);
	if(mixValue.type == ValueTypeError)
		return mixValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int n = nValue.v.floatValue;
		struct Voice *voice = &core->machine->audioRegisters.voices[n];
		if(volValue.type != ValueTypeNull)
		{
			voice->status.volume = volValue.v.floatValue;
		}
		if(mixValue.type != ValueTypeNull)
		{
			int mix = mixValue.v.floatValue;
			voice->status.mix = mix;
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_ENVELOPE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// ENVELOPE
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_VOICES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// attack value
	struct TypedValue attValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(attValue.type == ValueTypeError)
		return attValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// decay value
	struct TypedValue decValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(decValue.type == ValueTypeError)
		return decValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// sustain value
	struct TypedValue susValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(susValue.type == ValueTypeError)
		return susValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// release value
	struct TypedValue relValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(relValue.type == ValueTypeError)
		return relValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int n = nValue.v.floatValue;
		struct Voice *voice = &core->machine->audioRegisters.voices[n];
		if(attValue.type != ValueTypeNull)
		{
			voice->envA = attValue.v.floatValue;
		}
		if(decValue.type != ValueTypeNull)
		{
			voice->envD = decValue.v.floatValue;
		}
		if(susValue.type != ValueTypeNull)
		{
			voice->envS = susValue.v.floatValue;
		}
		if(relValue.type != ValueTypeNull)
		{
			voice->envR = relValue.v.floatValue;
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_LFO(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// LFO
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_VOICES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// rate value
	struct TypedValue rateValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(rateValue.type == ValueTypeError)
		return rateValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// osc amount value
	struct TypedValue oscValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(oscValue.type == ValueTypeError)
		return oscValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// vol amount value
	struct TypedValue volValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(volValue.type == ValueTypeError)
		return volValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// pw amount value
	struct TypedValue pwValue = itp_evaluateOptionalNumericExpression(core, 0, 15);
	if(pwValue.type == ValueTypeError)
		return pwValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int n = nValue.v.floatValue;
		struct Voice *voice = &core->machine->audioRegisters.voices[n];
		if(rateValue.type != ValueTypeNull)
		{
			voice->lfoFrequency = rateValue.v.floatValue;
		}
		if(oscValue.type != ValueTypeNull)
		{
			voice->lfoOscAmount = oscValue.v.floatValue;
		}
		if(volValue.type != ValueTypeNull)
		{
			voice->lfoVolAmount = volValue.v.floatValue;
		}
		if(pwValue.type != ValueTypeNull)
		{
			voice->lfoPWAmount = pwValue.v.floatValue;
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_LFO_A(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// LFO.A
	++interpreter->pc;

	// obsolete syntax!

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_VOICES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	struct Voice *voice = NULL;
	if(interpreter->pass == PassRun)
	{
		int n = nValue.v.floatValue;
		voice = &core->machine->audioRegisters.voices[n];
	}

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	union LFOAttributes attr;
	if(voice)
		attr = voice->lfoAttr;
	else
		attr.value = 0;

	// attr value
	struct TypedValue attrValue = itp_evaluateLFOAttributes(core, attr);
	if(attrValue.type == ValueTypeError)
		return attrValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		voice->lfoAttr.value = attrValue.v.floatValue;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_LFO_WAVE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// LFO WAVE
	++interpreter->pc;
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_VOICES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// wave value
	struct TypedValue wavValue = itp_evaluateOptionalNumericExpression(core, 0, 3);
	if(wavValue.type == ValueTypeError)
		return wavValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// inv value
	struct TypedValue invValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
	if(invValue.type == ValueTypeError)
		return invValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// env value
	struct TypedValue envValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
	if(envValue.type == ValueTypeError)
		return envValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// tri value
	struct TypedValue triValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
	if(triValue.type == ValueTypeError)
		return triValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int n = nValue.v.floatValue;
		struct Voice *voice = &core->machine->audioRegisters.voices[n];

		if(wavValue.type != ValueTypeNull)
			voice->lfoAttr.wave = wavValue.v.floatValue;
		if(invValue.type != ValueTypeNull)
			voice->lfoAttr.invert = invValue.v.floatValue ? 1 : 0;
		if(envValue.type != ValueTypeNull)
			voice->lfoAttr.envMode = envValue.v.floatValue ? 1 : 0;
		if(triValue.type != ValueTypeNull)
			voice->lfoAttr.trigger = triValue.v.floatValue ? 1 : 0;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_PLAY(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// PLAY
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_VOICES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// pitch value
	struct TypedValue pValue = itp_evaluateNumericExpression(core, 0, 96);
	if(pValue.type == ValueTypeError)
		return pValue.v.errorCode;

	int len = -1;
	if(interpreter->pc->type == TokenComma)
	{
		// comma
		++interpreter->pc;

		// length value
		struct TypedValue lenValue = itp_evaluateNumericExpression(core, 0, 255);
		if(lenValue.type == ValueTypeError)
			return lenValue.v.errorCode;

		len = lenValue.v.floatValue;
	}

	int sound = -1;
	if(interpreter->pc->type == TokenSOUND)
	{
		// SOUND
		++interpreter->pc;

		// length value
		struct TypedValue sValue = itp_evaluateNumericExpression(core, 0, NUM_SOUNDS - 1);
		if(sValue.type == ValueTypeError)
			return sValue.v.errorCode;

		sound = sValue.v.floatValue;
	}

	if(interpreter->pass == PassRun)
	{
		audlib_play(&core->interpreter->audioLib, nValue.v.floatValue, pValue.v.floatValue, len, sound);
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_STOP(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// STOP
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateOptionalNumericExpression(core, 0, NUM_VOICES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		if(nValue.type != ValueTypeNull)
		{
			int n = nValue.v.floatValue;
			audlib_stopVoice(&interpreter->audioLib, n);
		}
		else
		{
			audlib_stopAll(&interpreter->audioLib);
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_MUSIC(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// MUSIC
	++interpreter->pc;

	// pattern value
	struct TypedValue pValue = itp_evaluateOptionalNumericExpression(core, 0, NUM_PATTERNS - 1);
	if(pValue.type == ValueTypeError)
		return pValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int startPattern = (pValue.type != ValueTypeNull) ? pValue.v.floatValue : 0;
		audlib_playMusic(&interpreter->audioLib, startPattern);
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_TRACK(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// TRACK
	++interpreter->pc;

	// track value
	struct TypedValue tValue = itp_evaluateNumericExpression(core, 0, NUM_TRACKS - 1);
	if(tValue.type == ValueTypeError)
		return tValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// voice value
	struct TypedValue vValue = itp_evaluateNumericExpression(core, 0, NUM_VOICES - 1);
	if(vValue.type == ValueTypeError)
		return vValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		audlib_playTrack(&interpreter->audioLib, tValue.v.floatValue, vValue.v.floatValue);
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_SOUND_SOURCE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SOUND
	++interpreter->pc;

	// SOURCE
	++interpreter->pc;

	// address value
	struct TypedValue aValue = itp_evaluateNumericExpression(core, 0, VM_MAX);
	if(aValue.type == ValueTypeError)
		return aValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		interpreter->audioLib.sourceAddress = aValue.v.floatValue;
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_MUSIC(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// MUSIC
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		int x = xValue.v.floatValue;
		struct ComposerPlayer *player = &interpreter->audioLib.musicPlayer;
		switch(x)
		{
		case 0:
			value.v.floatValue = player->index;
			break;
		case 1:
			value.v.floatValue = player->row;
			break;
		case 2:
			value.v.floatValue = player->tick;
			break;
		case 3:
			value.v.floatValue = player->speed;
			break;
		default:
			return val_makeError(ErrorInvalidParameter);
		}
	}
	return value;
}

enum ErrorCode cmd_HAPTIC(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// HAPTIC
	++interpreter->pc;

	// address value
	struct TypedValue value = itp_evaluateNumericExpression(core, 0, 9);
	if(value.type == ValueTypeError)
		return value.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		core->machine->ioRegisters.haptic = (uint8_t)value.v.floatValue;
		delegate_controlsDidChange(core);
	}

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>
#include <math.h>

enum ErrorCode cmd_BG(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// BG
	++interpreter->pc;

	// bg value
	struct TypedValue bgValue = itp_evaluateNumericExpression(core, 0, 3);
	if(bgValue.type == ValueTypeError)
		return bgValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		interpreter->textLib.bg = bgValue.v.floatValue;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_BG_SOURCE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// BG SOURCE
	++interpreter->pc;
	++interpreter->pc;

	// address value
	struct TypedValue aValue = itp_evaluateNumericExpression(core, 0, VM_MAX);
	if(aValue.type == ValueTypeError)
		return aValue.v.errorCode;

	int w = 0;
	if(interpreter->pc->type == TokenComma)
	{
		// comma
		++interpreter->pc;

		// width value
		struct TypedValue wValue = itp_evaluateNumericExpression(core, 1, VM_MAX);
		if(wValue.type == ValueTypeError)
			return wValue.v.errorCode;

		w = wValue.v.floatValue;
	}

	int h = 0;
	if(interpreter->pc->type == TokenComma)
	{
		// comma
		++interpreter->pc;

		// height value
		struct TypedValue hValue = itp_evaluateNumericExpression(core, 1, VM_MAX);
		if(hValue.type == ValueTypeError)
			return hValue.v.errorCode;

		h = hValue.v.floatValue;
	}

	if(interpreter->pass == PassRun)
	{
		int address = aValue.v.floatValue;
		if(w > 0)
		{
			core->interpreter->textLib.sourceAddress = address;
			core->interpreter->textLib.sourceWidth = w;
			core->interpreter->textLib.sourceHeight = h;
		}
		else
		{
			// data with preceding size (W x H)
			core->interpreter->textLib.sourceAddress = address + 4;
			core->interpreter->textLib.sourceWidth = machine_peek(core, address + 2);
			core->interpreter->textLib.sourceHeight = machine_peek(core, address + 3);
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_BG_COPY(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// BG COPY
	++interpreter->pc;
	++interpreter->pc;

	// src X value
	struct TypedValue srcXValue = itp_evaluateNumericExpression(core, 0, VM_MAX);
	if(srcXValue.type == ValueTypeError)
		return srcXValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// src Y value
	struct TypedValue srcYValue = itp_evaluateNumericExpression(core, 0, VM_MAX);
	if(srcYValue.type == ValueTypeError)
		return srcYValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// width value
	struct TypedValue wValue = itp_evaluateNumericExpression(core, 0, PLANE_COLUMNS);
	if(wValue.type == ValueTypeError)
		return wValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// height value
	struct TypedValue hValue = itp_evaluateNumericExpression(core, 0, PLANE_ROWS);
	if(hValue.type == ValueTypeError)
		return hValue.v.errorCode;

	// TO
	if(interpreter->pc->type != TokenTO)
		return ErrorSyntax;
	++interpreter->pc;

	// dst X value
	struct TypedValue dstXValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(dstXValue.type == ValueTypeError)
		return dstXValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// dst Y value
	struct TypedValue dstYValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(dstYValue.type == ValueTypeError)
		return dstYValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		txtlib_copyBackground(&interpreter->textLib,
			srcXValue.v.floatValue,
			srcYValue.v.floatValue,
			wValue.v.floatValue,
			hValue.v.floatValue,
			dstXValue.v.floatValue,
			dstYValue.v.floatValue);
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_BG_SCROLL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// BG SCROLL
	++interpreter->pc;
	++interpreter->pc;

	// x1 value
	struct TypedValue x1Value = itp_evaluateNumericExpression(core, 0, PLANE_COLUMNS - 1);
	if(x1Value.type == ValueTypeError)
		return x1Value.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y1 value
	struct TypedValue y1Value = itp_evaluateNumericExpression(core, 0, PLANE_ROWS - 1);
	if(y1Value.type == ValueTypeError)
		return y1Value.v.errorCode;

	// TO
	if(interpreter->pc->type != TokenTO)
		return ErrorSyntax;
	++interpreter->pc;

	// x2 value
	struct TypedValue x2Value = itp_evaluateNumericExpression(core, 0, PLANE_COLUMNS - 1);
	if(x2Value.type == ValueTypeError)
		return x2Value.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y2 value
	struct TypedValue y2Value = itp_evaluateNumericExpression(core, 0, PLANE_ROWS - 1);
	if(y2Value.type == ValueTypeError)
		return y2Value.v.errorCode;

	// STEP
	if(interpreter->pc->type != TokenSTEP)
		return ErrorSyntax;
	++interpreter->pc;

	// dx value
	struct TypedValue dxValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(dxValue.type == ValueTypeError)
		return dxValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// dy value
	struct TypedValue dyValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(dyValue.type == ValueTypeError)
		return dyValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		txtlib_scrollBackground(&interpreter->textLib,
			x1Value.v.floatValue,
			y1Value.v.floatValue,
			x2Value.v.floatValue,
			y2Value.v.floatValue,
			dxValue.v.floatValue,
			dyValue.v.floatValue);
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_ATTR(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// ATTR
	++interpreter->pc;

	// attributes value
	struct TypedValue aValue = itp_evaluateCharAttributes(core, interpreter->textLib.charAttr);
	if(aValue.type == ValueTypeError)
		return aValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		interpreter->textLib.charAttr.value = aValue.v.floatValue;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_PAL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// PAL
	++interpreter->pc;

	// value
	struct TypedValue value = itp_evaluateNumericExpression(core, 0, NUM_PALETTES - 1);
	if(value.type == ValueTypeError)
		return value.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		interpreter->textLib.charAttr.palette = value.v.floatValue;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_FLIP(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// FLIP
	++interpreter->pc;

	// x value
	struct TypedValue fxValue = itp_evaluateOptionalExpression(core, TypeClassNumeric);
	// struct TypedValue fxValue = itp_evaluateNumericExpression(core, -1, 1);
	if(fxValue.type == ValueTypeError)
		return fxValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y value
	struct TypedValue fyValue = itp_evaluateOptionalExpression(core, TypeClassNumeric);
	// struct TypedValue fyValue = itp_evaluateNumericExpression(core, -1, 1);
	if(fyValue.type == ValueTypeError)
		return fyValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		if(fxValue.type == ValueTypeFloat)
			interpreter->textLib.charAttr.flipX = fxValue.v.floatValue == 0 ? 0 : 1;
		// interpreter->textLib.charAttr.flipX = fxValue.v.floatValue ? 1 : 0;
		if(fyValue.type == ValueTypeFloat)
			interpreter->textLib.charAttr.flipY = fyValue.v.floatValue == 0 ? 0 : 1;
		// interpreter->textLib.charAttr.flipY = fyValue.v.floatValue ? 1 : 0;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_PRIO(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// PRIO
	++interpreter->pc;

	// value
	struct TypedValue value = itp_evaluateNumericExpression(core, -1, 1);
	if(value.type == ValueTypeError)
		return value.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		interpreter->textLib.charAttr.priority = value.v.floatValue ? 1 : 0;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_BG_FILL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// BG FILL
	++interpreter->pc;
	++interpreter->pc;

	// x1 value
	struct TypedValue x1Value = itp_evaluateExpression(core, TypeClassNumeric);
	if(x1Value.type == ValueTypeError)
		return x1Value.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y1 value
	struct TypedValue y1Value = itp_evaluateExpression(core, TypeClassNumeric);
	if(y1Value.type == ValueTypeError)
		return y1Value.v.errorCode;

	// TO
	if(interpreter->pc->type != TokenTO)
		return ErrorSyntax;
	++interpreter->pc;

	// x2 value
	struct TypedValue x2Value = itp_evaluateExpression(core, TypeClassNumeric);
	if(x2Value.type == ValueTypeError)
		return x2Value.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y2 value
	struct TypedValue y2Value = itp_evaluateExpression(core, TypeClassNumeric);
	if(y2Value.type == ValueTypeError)
		return y2Value.v.errorCode;

	// CHAR
	if(interpreter->pc->type == TokenCHAR)
	{
		++interpreter->pc;

		// write character with current attributes

		// character value
		struct TypedValue cValue = itp_evaluateNumericExpression(core, 0, NUM_CHARACTERS - 1);
		if(cValue.type == ValueTypeError)
			return cValue.v.errorCode;

		if(interpreter->pass == PassRun)
		{
			txtlib_setCells(&interpreter->textLib,
				floorf(x1Value.v.floatValue),
				floorf(y1Value.v.floatValue),
				floorf(x2Value.v.floatValue),
				floorf(y2Value.v.floatValue),
				cValue.v.floatValue);
		}
	}
	else
	{
		// write current attributes (obsolete syntax!)

		if(interpreter->pass == PassRun)
		{
			txtlib_setCells(&interpreter->textLib,
				floorf(x1Value.v.floatValue),
				floorf(y1Value.v.floatValue),
				floorf(x2Value.v.floatValue),
				floorf(y2Value.v.floatValue),
				-1);
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_BG_TINT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// BG TINT
	++interpreter->pc;
	++interpreter->pc;

	// x1 value
	struct TypedValue x1Value = itp_evaluateExpression(core, TypeClassNumeric);
	if(x1Value.type == ValueTypeError)
		return x1Value.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y1 value
	struct TypedValue y1Value = itp_evaluateExpression(core, TypeClassNumeric);
	if(y1Value.type == ValueTypeError)
		return y1Value.v.errorCode;

	// TO
	if(interpreter->pc->type != TokenTO)
		return ErrorSyntax;
	++interpreter->pc;

	// x2 value
	struct TypedValue x2Value = itp_evaluateExpression(core, TypeClassNumeric);
	if(x2Value.type == ValueTypeError)
		return x2Value.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y2 value
	struct TypedValue y2Value = itp_evaluateExpression(core, TypeClassNumeric);
	if(y2Value.type == ValueTypeError)
		return y2Value.v.errorCode;

	struct SimpleAttributes attrs;
	enum ErrorCode attrsError = itp_evaluateSimpleAttributes(core, &attrs);
	if(attrsError != ErrorNone)
		return attrsError;

	if(interpreter->pass == PassRun)
	{
		txtlib_setCellsAttr(&interpreter->textLib,
			floorf(x1Value.v.floatValue),
			floorf(y1Value.v.floatValue),
			floorf(x2Value.v.floatValue),
			floorf(y2Value.v.floatValue),
			attrs.pal,
			attrs.flipX,
			attrs.flipY,
			attrs.prio);
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_CELL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// CELL
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(yValue.type == ValueTypeError)
		return yValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// character value
	struct TypedValue cValue = itp_evaluateOptionalNumericExpression(core, 0, NUM_CHARACTERS - 1);
	if(cValue.type == ValueTypeError)
		return cValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int c = (cValue.type == ValueTypeFloat) ? cValue.v.floatValue : -1;
		txtlib_setCell(&interpreter->textLib, floorf(xValue.v.floatValue), floorf(yValue.v.floatValue), c);
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_CELL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// CELL.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(yValue.type == ValueTypeError)
		return yValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		struct Cell *cell =
			txtlib_getCell(&interpreter->textLib, floorf(xValue.v.floatValue), floorf(yValue.v.floatValue));
		if(type == TokenCELLA)
		{
			value.v.floatValue = cell->attr.value;
		}
		else if(type == TokenCELLC)
		{
			value.v.floatValue = cell->character;
		}
		else
		{
			assert(0);
		}
	}
	return value;
}

enum ErrorCode cmd_MCELL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// MCELL
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateNumericExpression(core, 0, interpreter->textLib.sourceWidth - 1);
	if(xValue.type == ValueTypeError)
		return xValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateNumericExpression(core, 0, interpreter->textLib.sourceHeight - 1);
	if(yValue.type == ValueTypeError)
		return yValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// character value
	struct TypedValue cValue = itp_evaluateOptionalNumericExpression(core, 0, NUM_CHARACTERS - 1);
	if(cValue.type == ValueTypeError)
		return cValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int c = (cValue.type == ValueTypeFloat) ? cValue.v.floatValue : -1;
		bool success = txtlib_setSourceCell(&interpreter->textLib, xValue.v.floatValue, yValue.v.floatValue, c);
		if(!success)
			return ErrorIllegalMemoryAccess;
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_MCELL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// MCELL.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(yValue.type == ValueTypeError)
		return yValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		int x = floorf(xValue.v.floatValue);
		int y = floorf(yValue.v.floatValue);
		value.v.floatValue = txtlib_getSourceCell(&interpreter->textLib, x, y, (type == TokenMCELLA));
	}
	return value;
}

enum ErrorCode cmd_TINT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// TINT
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(yValue.type == ValueTypeError)
		return yValue.v.errorCode;

	struct SimpleAttributes attrs;
	enum ErrorCode attrsError = itp_evaluateSimpleAttributes(core, &attrs);
	if(attrsError != ErrorNone)
		return attrsError;

	if(interpreter->pass == PassRun)
	{
		struct Cell *cell =
			txtlib_getCell(&interpreter->textLib, floorf(xValue.v.floatValue), floorf(yValue.v.floatValue));
		if(attrs.pal >= 0)
			cell->attr.palette = attrs.pal;
		if(attrs.flipX >= 0)
			cell->attr.flipX = attrs.flipX;
		if(attrs.flipY >= 0)
			cell->attr.flipY = attrs.flipY;
		if(attrs.prio >= 0)
			cell->attr.priority = attrs.prio;
	}

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>

enum ErrorCode cmd_END(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt && !interpreter->thumbnail)
		return ErrorNotAllowedInInterrupt;

	// END
	++interpreter->pc;

	if(interpreter->pass == PassRun)
	{
		itp_endProgram(core);
		return ErrorNone;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_ASSERT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// ASSERT
	++interpreter->pc;

	// ASSERT expression
	struct TypedValue value = itp_evaluateExpression(core, TypeClassNumeric);
	if(value.type == ValueTypeError)
		return value.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		if(is_zero_approx(value.v.floatValue))
			return ErrorAssertionFailed;
		++interpreter->numAssertions;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_IF(struct Core *core, bool isAfterBlockElse)
{
	struct Interpreter *interpreter = core->interpreter;

	// IF
	struct Token *tokenIF = interpreter->pc;
	++interpreter->pc;

	// Expression
	struct TypedValue value = itp_evaluateExpression(core, TypeClassNumeric);
	if(value.type == ValueTypeError)
		return value.v.errorCode;

	// THEN
	if(interpreter->pc->type != TokenTHEN)
		return ErrorSyntax;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		if(interpreter->pc->type == TokenEol)
		{
			// IF block
			if(interpreter->isSingleLineIf)
				return ErrorExpectedCommand;
			enum ErrorCode errorCode =
				lab_pushLabelStackItem(interpreter, isAfterBlockElse ? LabelTypeELSEIF : LabelTypeIF, tokenIF);
			if(errorCode != ErrorNone)
				return errorCode;

			// Eol
			++interpreter->pc;
		}
		else
		{
			// single line IF
			interpreter->isSingleLineIf = true;
			struct Token *token = interpreter->pc;
			while(token->type != TokenEol && token->type != TokenELSE)
			{
				token++;
			}
			tokenIF->jumpToken = token + 1; // after ELSE or Eol
		}
	}
	else if(interpreter->pass == PassRun)
	{
		if(value.v.floatValue == 0)
		{
			interpreter->pc = tokenIF->jumpToken; // after ELSE or END IF, or Eol for single line
		}
	}

	return ErrorNone;
}

enum ErrorCode cmd_ELSE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// ELSE
	struct Token *tokenELSE = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		if(interpreter->isSingleLineIf)
		{
			if(interpreter->pc->type == TokenEol)
				return ErrorExpectedCommand;
			struct Token *token = interpreter->pc;
			while(token->type != TokenEol)
			{
				token++;
			}
			tokenELSE->jumpToken = token + 1; // after Eol
		}
		else
		{
			struct LabelStackItem *item = lab_popLabelStackItem(interpreter);
			if(!item)
				return ErrorElseWithoutIf;
			if(item->type == LabelTypeIF)
			{
				item->token->jumpToken = interpreter->pc;
			}
			else if(item->type == LabelTypeELSEIF)
			{
				item->token->jumpToken = interpreter->pc;

				item = lab_popLabelStackItem(interpreter);
				assert(item->type == LabelTypeELSE);
				item->token->jumpToken = tokenELSE;
			}
			else
			{
				return ErrorElseWithoutIf;
			}

			enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeELSE, tokenELSE);
			if(errorCode != ErrorNone)
				return errorCode;

			if(interpreter->pc->type == TokenIF)
			{
				return cmd_IF(core, true);
			}
			else
			{
				// Eol
				if(interpreter->pc->type != TokenEol)
					return ErrorSyntax;
				++interpreter->pc;
			}
		}
	}
	else if(interpreter->pass == PassRun)
	{
		interpreter->pc = tokenELSE->jumpToken; // after END IF, or Eol for single line
	}
	return ErrorNone;
}

enum ErrorCode cmd_END_IF(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// END IF
	++interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		struct LabelStackItem *item = lab_popLabelStackItem(interpreter);
		if(!item)
		{
			return ErrorEndIfWithoutIf;
		}
		else if(item->type == LabelTypeIF || item->type == LabelTypeELSE)
		{
			item->token->jumpToken = interpreter->pc;
		}
		else if(item->type == LabelTypeELSEIF)
		{
			item->token->jumpToken = interpreter->pc;

			item = lab_popLabelStackItem(interpreter);
			assert(item->type == LabelTypeELSE);
			item->token->jumpToken = interpreter->pc;
		}
		else
		{
			return ErrorEndIfWithoutIf;
		}
	}

	// Eol
	if(interpreter->pc->type != TokenEol)
		return ErrorSyntax;
	++interpreter->pc;

	return ErrorNone;
}

enum ErrorCode cmd_FOR(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// FOR
	struct Token *tokenFOR = interpreter->pc;
	++interpreter->pc;

	// Variable
	struct Token *tokenFORVar = interpreter->pc;
	enum ErrorCode errorCode = ErrorNone;
	enum ValueType valueType = ValueTypeNull;
	union Value *varValue = itp_readVariable(core, &valueType, &errorCode, true);
	if(!varValue)
		return errorCode;
	if(valueType != ValueTypeFloat)
		return ErrorTypeMismatch;

	// Eq
	if(interpreter->pc->type != TokenEq)
		return ErrorSyntax;
	++interpreter->pc;

	// start value
	struct TypedValue startValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(startValue.type == ValueTypeError)
		return startValue.v.errorCode;

	// TO
	if(interpreter->pc->type != TokenTO)
		return ErrorSyntax;
	++interpreter->pc;

	// limit value
	struct Token *tokenFORLimit = interpreter->pc;
	struct TypedValue limitValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(limitValue.type == ValueTypeError)
		return limitValue.v.errorCode;

	// STEP
	struct TypedValue stepValue;
	if(interpreter->pc->type == TokenSTEP)
	{
		++interpreter->pc;

		// step value
		stepValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(stepValue.type == ValueTypeError)
			return stepValue.v.errorCode;
	}
	else
	{
		stepValue.type = ValueTypeFloat;
		stepValue.v.floatValue = 1.0f;
	}

	if(interpreter->pass == PassPrepare)
	{
		lab_pushLabelStackItem(interpreter, LabelTypeFORLimit, tokenFORLimit);
		lab_pushLabelStackItem(interpreter, LabelTypeFORVar, tokenFORVar);
		enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeFOR, tokenFOR);
		if(errorCode != ErrorNone)
			return errorCode;

		// Eol
		if(interpreter->pc->type != TokenEol)
			return ErrorSyntax;
		++interpreter->pc;
	}
	else if(interpreter->pass == PassRun)
	{
		varValue->floatValue = startValue.v.floatValue;

		// limit check
		if((stepValue.v.floatValue > 0 && varValue->floatValue > limitValue.v.floatValue) ||
		   (stepValue.v.floatValue < 0 && varValue->floatValue < limitValue.v.floatValue))
		{
			interpreter->pc = tokenFOR->jumpToken; // after NEXT's Eol
		}
		else
		{
			// Eol
			if(interpreter->pc->type != TokenEol)
				return ErrorSyntax;
			++interpreter->pc;
		}
	}

	return ErrorNone;
}

enum ErrorCode cmd_NEXT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	struct LabelStackItem *itemFORLimit = NULL;
	struct LabelStackItem *itemFORVar = NULL;
	struct LabelStackItem *itemFOR = NULL;

	if(interpreter->pass == PassPrepare)
	{
		itemFOR = lab_popLabelStackItem(interpreter);
		if(!itemFOR || itemFOR->type != LabelTypeFOR)
			return ErrorNextWithoutFor;

		itemFORVar = lab_popLabelStackItem(interpreter);
		assert(itemFORVar && itemFORVar->type == LabelTypeFORVar);

		itemFORLimit = lab_popLabelStackItem(interpreter);
		assert(itemFORLimit && itemFORLimit->type == LabelTypeFORLimit);
	}

	// NEXT
	struct Token *tokenNEXT = interpreter->pc;
	++interpreter->pc;

	// Variable
	enum ErrorCode errorCode = ErrorNone;
	struct Token *tokenVar = interpreter->pc;
	enum ValueType valueType = ValueTypeNull;
	union Value *varValue = itp_readVariable(core, &valueType, &errorCode, true);
	if(!varValue)
		return errorCode;
	if(valueType != ValueTypeFloat)
		return ErrorTypeMismatch;

	if(interpreter->pass == PassPrepare)
	{
		if(tokenVar->symbolIndex != itemFORVar->token->symbolIndex)
			return ErrorNextWithoutFor;
	}

	// Eol
	if(interpreter->pc->type != TokenEol)
		return ErrorSyntax;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		itemFOR->token->jumpToken = interpreter->pc;
		tokenNEXT->jumpToken = itemFORLimit->token;
	}
	else if(interpreter->pass == PassRun)
	{
		struct Token *storedPc = interpreter->pc;
		interpreter->pc = tokenNEXT->jumpToken;

		// limit value
		struct TypedValue limitValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(limitValue.type == ValueTypeError)
			return limitValue.v.errorCode;

		// STEP
		struct TypedValue stepValue;
		if(interpreter->pc->type == TokenSTEP)
		{
			++interpreter->pc;

			// step value
			stepValue = itp_evaluateExpression(core, TypeClassNumeric);
			if(stepValue.type == ValueTypeError)
				return stepValue.v.errorCode;
		}
		else
		{
			stepValue.type = ValueTypeFloat;
			stepValue.v.floatValue = 1.0f;
		}

		// Eol
		if(interpreter->pc->type != TokenEol)
			return ErrorSyntax;
		++interpreter->pc;

		varValue->floatValue += stepValue.v.floatValue;

		// limit check
		if((stepValue.v.floatValue > 0 && varValue->floatValue > limitValue.v.floatValue) ||
		   (stepValue.v.floatValue < 0 && varValue->floatValue < limitValue.v.floatValue))
		{
			interpreter->pc = storedPc; // after NEXT's Eol
		}
	}

	return ErrorNone;
}

enum ErrorCode cmd_GOTO(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->pass == PassRun && interpreter->thumbnail)
		return ErrorNotAllowedInThumbnail;

	// GOTO
	struct Token *tokenGOTO = interpreter->pc;
	++interpreter->pc;

	// Identifier
	if(interpreter->pc->type != TokenIdentifier)
		return ErrorExpectedLabel;
	struct Token *tokenIdentifier = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, tokenIdentifier->symbolIndex);
		if(!item)
			return ErrorUndefinedLabel;
		tokenGOTO->jumpToken = item->token;

		return itp_endOfCommand(interpreter);
	}
	else if(interpreter->pass == PassRun)
	{
		interpreter->pc = tokenGOTO->jumpToken; // after label
		if(interpreter->logGoto)
			log_goto(core, tokenIdentifier->symbolIndex);
	}
	return ErrorNone;
}

enum ErrorCode cmd_GOSUB(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->pass == PassRun && interpreter->thumbnail)
		return ErrorNotAllowedInThumbnail;

	// GOSUB
	struct Token *tokenGOSUB = interpreter->pc;
	++interpreter->pc;

	// Identifier
	if(interpreter->pc->type != TokenIdentifier)
		return ErrorExpectedLabel;
	struct Token *tokenIdentifier = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, tokenIdentifier->symbolIndex);
		if(!item)
			return ErrorUndefinedLabel;
		tokenGOSUB->jumpToken = item->token;

		return itp_endOfCommand(interpreter);
	}
	else if(interpreter->pass == PassRun)
	{
		enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeGOSUB, interpreter->pc);
		if(errorCode != ErrorNone)
			return errorCode;

		interpreter->pc = tokenGOSUB->jumpToken; // after label
		if(interpreter->logGosub)
			log_gosub(core, tokenIdentifier->symbolIndex);
	}
	return ErrorNone;
}

enum ErrorCode cmd_RETURN(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->pass == PassRun && interpreter->thumbnail)
		return ErrorNotAllowedInThumbnail;

	// RETURN
	struct Token *tokenRETURN = interpreter->pc;
	++interpreter->pc;

	// Identifier
	struct Token *tokenIdentifier = NULL;
	if(interpreter->pc->type == TokenIdentifier)
	{
		tokenIdentifier = interpreter->pc;
		++interpreter->pc;
	}

	if(interpreter->pass == PassPrepare)
	{
		if(tokenIdentifier)
		{
			struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, tokenIdentifier->symbolIndex);
			if(!item)
				return ErrorUndefinedLabel;
			tokenRETURN->jumpToken = item->token;
		}
	}
	else if(interpreter->pass == PassRun)
	{
		struct LabelStackItem *itemGOSUB = lab_popLabelStackItem(interpreter);
		if(!itemGOSUB)
			return ErrorReturnWithoutGosub;

		if(itemGOSUB->type == LabelTypeGOSUB)
		{
			if(tokenRETURN->jumpToken)
			{
				// jump to label
				interpreter->pc = tokenRETURN->jumpToken; // after label
				// clear stack
				interpreter->numLabelStackItems = 0;
				if(interpreter->logGosub)
					log_return(core, true);
			}
			else
			{
				// jump back
				interpreter->pc = itemGOSUB->token; // after GOSUB
				if(interpreter->logGosub)
					log_return(core, false);
			}
		}
		else
		{
			return ErrorReturnWithoutGosub;
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_WAIT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt && !interpreter->thumbnail)
		return ErrorNotAllowedInInterrupt;

	// WAIT
	++interpreter->pc;

	int wait = 0;
	if(interpreter->pc->type == TokenVBL)
	{
		// VBL
		++interpreter->pc;
	}
	else if(interpreter->pc->type == TokenTAP)
	{
		++interpreter->pc;
		if(interpreter->pass == PassRun)
		{
			interpreter->exitEvaluation = true;
			interpreter->waitTap = true;
		}
	}
	else
	{
		// value
		struct TypedValue value = itp_evaluateNumericExpression(core, 1, VM_MAX);
		if(value.type == ValueTypeError)
			return value.v.errorCode;
		wait = value.v.floatValue - 1;
	}

	if(interpreter->pass == PassRun)
	{
		if(interpreter->thumbnail)
		{
			itp_endProgram(core);
			interpreter->exitEvaluation = true;
			return ErrorNone;
		}

		interpreter->exitEvaluation = true;
		interpreter->waitCount = wait;
		if(interpreter->pauseAtWait)
			interpreter->state = StatePaused;
		interpreter->pauseAtWait = false;
	}
	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_ON(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// ON
	++interpreter->pc;

	// ON RASTER/VBL/PARTICLE/EMITTER/THUMBNAIL
	if(interpreter->pc->type == TokenRASTER || interpreter->pc->type == TokenVBL ||
	   interpreter->pc->type == TokenPARTICLE || interpreter->pc->type == TokenEMITTER ||
	   interpreter->pc->type == TokenTHUMBNAIL)
	{
		enum TokenType type = interpreter->pc->type;
		++interpreter->pc;

		if(interpreter->pc->type == TokenOFF)
		{
			// ON RASTER/VBL/PARTICLE/EMITTER OFF
			++interpreter->pc;

			if(interpreter->pass == PassRun)
			{
				if(type == TokenRASTER)
				{
					interpreter->currentOnRasterToken = NULL;
				}
				else if(type == TokenVBL)
				{
					interpreter->currentOnVBLToken = NULL;
				}
				else if(type == TokenPARTICLE)
				{
					interpreter->currentOnParticleToken = NULL;
				}
				else if(type == TokenEMITTER)
				{
					interpreter->currentOnEmitterToken = NULL;
				}
				else if(type == TokenTHUMBNAIL)
				{
					interpreter->currentOnThumbnailToken = NULL;
				}
			}
		}

		// ON RASTER/VBL/PARTICLE/EMITTER CALL
		else if(interpreter->pc->type == TokenCALL)
		{
			struct Token *tokenCALL = interpreter->pc;
			++interpreter->pc;

			// ON RASTER/VBL/PARTICLE/EMITTER CALL identifier
			if(interpreter->pc->type != TokenIdentifier)
				return ErrorExpectedSubprogramName;
			struct Token *tokenIdentifier = interpreter->pc;
			++interpreter->pc;

			if(interpreter->pass == PassPrepare)
			{
				struct SubItem *item = tok_getSub(&interpreter->tokenizer, tokenIdentifier->symbolIndex);
				if(!item)
					return ErrorUndefinedSubprogram;
				tokenCALL->jumpToken = item->token;
			}
			else if(interpreter->pass == PassRun)
			{
				if(type == TokenRASTER)
				{
					interpreter->currentOnRasterToken = tokenCALL->jumpToken;
				}
				else if(type == TokenVBL)
				{
					interpreter->currentOnVBLToken = tokenCALL->jumpToken;
				}
				else if(type == TokenPARTICLE)
				{
					interpreter->currentOnParticleToken = tokenCALL->jumpToken;
				}
				else if(type == TokenEMITTER)
				{
					interpreter->currentOnEmitterToken = tokenCALL->jumpToken;
				}
				else if(type == TokenTHUMBNAIL)
				{
					interpreter->currentOnThumbnailToken = tokenCALL->jumpToken;
				}
			}
		}
	}

	// ON n
	else
	{
		if(interpreter->pass == PassRun && interpreter->thumbnail)
			return ErrorNotAllowedInThumbnail;

		int numArguments = 0;

		struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, 255);
		if(nValue.type == ValueTypeError)
			return nValue.v.errorCode;
		int n = nValue.v.floatValue;

		struct Token *tokenGOTO = NULL;
		struct Token *tokenGOSUB = NULL;
		struct Token *tokenRESTORE = NULL;
		struct Token *tokenCALL = NULL;

		// ON n GOTO
		if(interpreter->pc->type == TokenGOTO)
		{
			tokenGOTO = interpreter->pc;
			++interpreter->pc;
		}

		// ON n GOSUB
		else if(interpreter->pc->type == TokenGOSUB)
		{
			tokenGOSUB = interpreter->pc;
			++interpreter->pc;
		}

		// ON n RESTORE
		else if(interpreter->pc->type == TokenRESTORE)
		{
			tokenRESTORE = interpreter->pc;
			++interpreter->pc;
		}

		// ON n CALL
		else if(interpreter->pc->type == TokenCALL)
		{
			tokenCALL = interpreter->pc;
			++interpreter->pc;

			// ON n CALL (
			if(interpreter->pc->type == TokenBracketOpen)
			{
				do
				{
					// ( or ,
					++interpreter->pc;

					// argument
					struct Token *tokens = interpreter->pc;
					if((interpreter->pc->type == TokenIdentifier || interpreter->pc->type == TokenStringIdentifier) &&
					   tokens[1].type == TokenBracketOpen && tokens[2].type == TokenBracketClose)
					{
						// pass array by reference
						if(interpreter->pass == PassRun)
						{
							struct ArrayVariable *variable =
								var_getArrayVariable(interpreter, interpreter->pc->symbolIndex, interpreter->subLevel);
							if(!variable)
								return ErrorArrayNotDimensionized;

							enum ErrorCode errorCode = ErrorNone;
							var_createArrayVariable(
								interpreter, &errorCode, numArguments + 1, interpreter->subLevel + 1, variable);
							if(errorCode != ErrorNone)
								return errorCode;
						}
						interpreter->pc += 3;
					}
					else
					{
						// expression
						struct TypedValue value = itp_evaluateExpression(core, TypeClassAny);
						if(value.type == ValueTypeError)
							return value.v.errorCode;

						if(interpreter->pass == PassRun)
						{
							enum ErrorCode errorCode = ErrorNone;
							if(interpreter->lastVariableValue)
							{
								// pass by reference (simple variable or array element)
								enum ErrorCode errorCode = ErrorNone;
								var_createSimpleVariable(interpreter,
									&errorCode,
									numArguments + 1,
									interpreter->subLevel + 1,
									value.type,
									interpreter->lastVariableValue);
								if(errorCode != ErrorNone)
									return errorCode;
							}
							else
							{
								// pass by value
								struct SimpleVariable *variable = var_createSimpleVariable(
									interpreter, &errorCode, numArguments + 1, interpreter->subLevel + 1, value.type, NULL);
								if(!variable)
									return errorCode;

								variable->v = value.v;
							}
						}
					}
					++numArguments;
				} while(interpreter->pc->type == TokenComma);

				// ON n CALL ( ... )
				if(interpreter->pc->type != TokenBracketClose)
					return ErrorSyntax;
				++interpreter->pc;
			}
		}

		else
		{
			return ErrorSyntax;
		}

		// skip non wanted identifier
		if(interpreter->pass == PassRun)
			while(n > 0)
			{
				++interpreter->pc;
				if(interpreter->pc->type != TokenComma)
					return tokenCALL ? ErrorExpectedSubprogramName : ErrorExpectedLabel;
				++interpreter->pc;
				--n;
			}

		// ON n GOTO/GOSUB/RESTORE/CALL identifier
		if(interpreter->pc->type != TokenIdentifier)
		{
			return tokenCALL ? ErrorExpectedSubprogramName : ErrorExpectedLabel;
		}
		struct Token *tokenIdentifier = interpreter->pc;
		++interpreter->pc;

		// ON n GOTO/GOSUB/RESTORE/CALL identifier, identifier
		while(interpreter->pc->type == TokenComma)
		{
			++interpreter->pc;
			if(interpreter->pc->type != TokenIdentifier)
				return ErrorSyntax;
			++interpreter->pc;
		}

		if(tokenGOTO)
		{
			struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, tokenIdentifier->symbolIndex);
			if(!item)
				return ErrorUndefinedSubprogram;
			tokenGOTO->jumpToken = item->token;
			if(interpreter->pass == PassRun)
			{
				interpreter->pc = tokenGOTO->jumpToken; // after label
			}
		}
		else if(tokenGOSUB)
		{
			struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, tokenIdentifier->symbolIndex);
			if(!item)
				return ErrorUndefinedLabel;
			tokenGOSUB->jumpToken = item->token;
			if(interpreter->pass == PassRun)
			{
				enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeGOSUB, interpreter->pc);
				if(errorCode != ErrorNone)
					return errorCode;

				interpreter->pc = tokenGOSUB->jumpToken; // after label
			}
		}
		else if(tokenRESTORE)
		{
			struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, tokenIdentifier->symbolIndex);
			if(!item)
				return ErrorUndefinedLabel;
			tokenRESTORE->jumpToken = item->token;
			if(interpreter->pass == PassRun)
			{
				dat_restoreData(interpreter, tokenRESTORE->jumpToken);
			}
		}
		else if(tokenCALL)
		{
			struct SubItem *item = tok_getSub(&interpreter->tokenizer, tokenIdentifier->symbolIndex);
			if(!item)
				return ErrorUndefinedSubprogram;
			tokenCALL->jumpToken = item->token;
			if(interpreter->pass == PassRun)
			{
				enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeCALL, interpreter->pc);
				if(errorCode != ErrorNone)
					return errorCode;

				interpreter->pc = tokenCALL->jumpToken; // after sub name
				interpreter->subLevel++;

				// parameters
				if(interpreter->pc->type == TokenBracketOpen)
				{
					int parameterIndex = 0;
					do
					{
						if(parameterIndex >= numArguments)
							return ErrorArgumentCountMismatch;

						// bracket or comma
						++interpreter->pc;

						// parameter
						struct Token *tokenIdentifier = interpreter->pc;
						if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
							return ErrorSyntax;
						enum ValueType varType = itp_getIdentifierTokenValueType(tokenIdentifier);

						struct Token *nextToken = interpreter->pc + 1;
						if(nextToken->type == TokenBracketOpen)
						{
							// array
							struct ArrayVariable *variable =
								var_getArrayVariable(interpreter, parameterIndex + 1, interpreter->subLevel);
							if(!variable || variable->type != varType)
								return ErrorTypeMismatch;

							variable->symbolIndex = tokenIdentifier->symbolIndex;

							interpreter->pc += 2;

							if(interpreter->pc->type != TokenBracketClose)
								return ErrorSyntax;
							++interpreter->pc;
						}
						else
						{
							// simple variable
							struct SimpleVariable *variable =
								var_getSimpleVariable(interpreter, parameterIndex + 1, interpreter->subLevel);
							if(!variable || variable->type != varType)
								return ErrorTypeMismatch;

							variable->symbolIndex = tokenIdentifier->symbolIndex;

							++interpreter->pc;
						}

						++parameterIndex;
					} while(interpreter->pc->type == TokenComma);

					if(parameterIndex < numArguments)
						return ErrorArgumentCountMismatch;

					if(interpreter->pc->type != TokenBracketClose)
						return ErrorSyntax;
					++interpreter->pc;
				}
				else if(numArguments > 0)
				{
					return ErrorArgumentCountMismatch;
				}

				return ErrorNone;
			}
		}
		else
			return ErrorNone;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_DO(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// DO
	struct Token *tokenDO = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeDO, tokenDO);
		if(errorCode != ErrorNone)
			return errorCode;
	}

	// Eol
	if(interpreter->pc->type != TokenEol)
		return ErrorSyntax;
	++interpreter->pc;

	return ErrorNone;
}

enum ErrorCode cmd_LOOP(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// LOOP
	struct Token *tokenLOOP = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		struct LabelStackItem *item = lab_popLabelStackItem(interpreter);
		if(!item || item->type != LabelTypeDO)
			return ErrorLoopWithoutDo;

		tokenLOOP->jumpToken = item->token + 1;
		item->token->jumpToken = tokenLOOP + 1;

		// Eol
		if(interpreter->pc->type != TokenEol)
			return ErrorSyntax;
		++interpreter->pc;
	}
	else if(interpreter->pass == PassRun)
	{
		interpreter->pc = tokenLOOP->jumpToken; // after DO
	}

	return ErrorNone;
}

enum ErrorCode cmd_REPEAT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// REPEAT
	struct Token *tokenREPEAT = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeREPEAT, tokenREPEAT);
		if(errorCode != ErrorNone)
			return errorCode;
	}

	// Eol
	if(interpreter->pc->type != TokenEol)
		return ErrorSyntax;
	++interpreter->pc;

	return ErrorNone;
}

enum ErrorCode cmd_UNTIL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// UNTIL
	struct Token *tokenUNTIL = interpreter->pc;
	++interpreter->pc;

	// Expression
	struct TypedValue value = itp_evaluateExpression(core, TypeClassNumeric);
	if(value.type == ValueTypeError)
		return value.v.errorCode;

	if(interpreter->pass == PassPrepare)
	{
		struct LabelStackItem *item = lab_popLabelStackItem(interpreter);
		if(!item || item->type != LabelTypeREPEAT)
			return ErrorUntilWithoutRepeat;

		tokenUNTIL->jumpToken = item->token + 1;
		item->token->jumpToken = interpreter->pc;

		// Eol
		if(interpreter->pc->type != TokenEol)
			return ErrorSyntax;
		++interpreter->pc;
	}
	else if(interpreter->pass == PassRun)
	{
		if(value.v.floatValue == 0)
		{
			interpreter->pc = tokenUNTIL->jumpToken; // after REPEAT
		}
		else
		{
			// Eol
			if(interpreter->pc->type != TokenEol)
				return ErrorSyntax;
			++interpreter->pc;
		}
	}

	return ErrorNone;
}

enum ErrorCode cmd_WHILE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// WHILE
	struct Token *tokenWHILE = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeWHILE, tokenWHILE);
		if(errorCode != ErrorNone)
			return errorCode;
	}

	// Expression
	struct TypedValue value = itp_evaluateExpression(core, TypeClassNumeric);
	if(value.type == ValueTypeError)
		return value.v.errorCode;

	// Eol
	if(interpreter->pc->type != TokenEol)
		return ErrorSyntax;
	++interpreter->pc;

	if(interpreter->pass == PassRun)
	{
		if(value.v.floatValue == 0)
		{
			interpreter->pc = tokenWHILE->jumpToken; // after WEND
		}
	}

	return ErrorNone;
}

enum ErrorCode cmd_WEND(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// WEND
	struct Token *tokenWEND = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		struct LabelStackItem *item = lab_popLabelStackItem(interpreter);
		if(!item || item->type != LabelTypeWHILE)
			return ErrorWendWithoutWhile;

		tokenWEND->jumpToken = item->token;
		item->token->jumpToken = tokenWEND + 1;

		// Eol
		if(interpreter->pc->type != TokenEol)
			return ErrorSyntax;
		++interpreter->pc;
	}
	else if(interpreter->pass == PassRun)
	{
		interpreter->pc = tokenWEND->jumpToken; // on WHILE
	}

	return ErrorNone;
}

enum ErrorCode cmd_EXIT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->pass == PassRun && interpreter->thumbnail)
		return ErrorNotAllowedInThumbnail;

	// EXIT
	struct Token *tokenEXIT = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		enum LabelType types[] = {LabelTypeFOR, LabelTypeDO, LabelTypeWHILE, LabelTypeREPEAT};
		struct LabelStackItem *item = lab_searchLabelStackItem(interpreter, types, 4);
		if(!item)
			return ErrorExitNotInsideLoop;

		tokenEXIT->jumpToken = item->token;

		return itp_endOfCommand(interpreter);
	}
	else if(interpreter->pass == PassRun)
	{
		interpreter->pc = tokenEXIT->jumpToken->jumpToken;
	}

	return ErrorNone;
}

enum ErrorCode cmd_SYSTEM(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SYSTEM
	++interpreter->pc;

	// type value
	struct TypedValue tValue = itp_evaluateNumericExpression(core, 0, 9);
	if(tValue.type == ValueTypeError)
		return tValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// setting value
	struct TypedValue sValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(sValue.type == ValueTypeError)
		return sValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		switch((int)tValue.v.floatValue)
		{
		case 0:
			core->machineInternals->isEnergySaving = (sValue.v.floatValue != 0.0f);
			break;

		case 1:
			core->machineInternals->planeColor0IsOpaque[0] = (sValue.v.floatValue != 0.0f);
			break;

		case 2:
			core->machineInternals->planeColor0IsOpaque[1] = (sValue.v.floatValue != 0.0f);
			break;

		case 3:
			core->machineInternals->planeColor0IsOpaque[2] = (sValue.v.floatValue != 0.0f);
			break;

		case 4:
			core->machineInternals->planeColor0IsOpaque[3] = (sValue.v.floatValue != 0.0f);
			break;

		case 5:
			core->machine->videoRegisters.attr.planeADoubled = (sValue.v.floatValue != 0.0f);
			break;

		case 6:
			core->machine->videoRegisters.attr.planeBDoubled = (sValue.v.floatValue != 0.0f);
			break;

		case 7:
			core->machine->videoRegisters.attr.planeCDoubled = (sValue.v.floatValue != 0.0f);
			break;

		case 8:
			core->machine->videoRegisters.attr.planeDDoubled = (sValue.v.floatValue != 0.0f);
			break;

		case 9:
			interpreter->lockPortrait = (sValue.v.floatValue != 0.0f);
			delegate_controlsDidChange(core);
			break;
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_COMPAT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// COMPAT
	++interpreter->pc;

	if(interpreter->pass == PassRun)
	{
		interpreter->compat = true;
		delegate_controlsDidChange(core);
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_PAUSE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt)
		return ErrorNotAllowedInInterrupt;

	// PAUSE
	++interpreter->pc;

	if(interpreter->pass == PassRun)
	{
		trigger_debugger(core);
	}

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


enum ErrorCode cmd_DATA(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->pass == PassPrepare)
	{
		if(!interpreter->firstData)
		{
			interpreter->firstData = interpreter->pc;
		}
		if(interpreter->lastData)
		{
			interpreter->lastData->jumpToken = interpreter->pc;
		}
		interpreter->lastData = interpreter->pc;
	}

	do
	{
		++interpreter->pc; // DATA at first, then comma

		if(interpreter->pc->type == TokenString)
		{
			++interpreter->pc;
		}
		else if(interpreter->pc->type == TokenFloat)
		{
			++interpreter->pc;
		}
		else if(interpreter->pc->type == TokenMinus)
		{
			++interpreter->pc;
			if(interpreter->pc->type != TokenFloat)
				return ErrorSyntax;
			++interpreter->pc;
		}
		else
		{
			return ErrorSyntax;
		}
	} while(interpreter->pc->type == TokenComma);

	// Eol
	if(interpreter->pc->type != TokenEol)
		return ErrorSyntax;
	++interpreter->pc;

	return ErrorNone;
}

enum ErrorCode cmd_READ(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	do
	{
		// READ at first, then comma
		++interpreter->pc;

		// variable
		enum ValueType varType = ValueTypeNull;
		enum ErrorCode errorCode = ErrorNone;
		union Value *varValue = itp_readVariable(core, &varType, &errorCode, true);
		if(!varValue)
			return errorCode;

		if(interpreter->pass == PassRun)
		{
			if(!interpreter->currentDataValueToken)
				return ErrorOutOfData;

			struct Token *dataValueToken = interpreter->currentDataValueToken;
			if(dataValueToken->type == TokenFloat)
			{
				if(varType != ValueTypeFloat)
					return ErrorTypeMismatch;
				varValue->floatValue = dataValueToken->floatValue;
			}
			else if(dataValueToken->type == TokenMinus)
			{
				if(varType != ValueTypeFloat)
					return ErrorTypeMismatch;
				interpreter->currentDataValueToken++;
				varValue->floatValue = -interpreter->currentDataValueToken->floatValue;
			}
			else if(dataValueToken->type == TokenString)
			{
				if(varType != ValueTypeString)
					return ErrorTypeMismatch;
				if(varValue->stringValue)
				{
					rcstring_release(varValue->stringValue);
				}
				varValue->stringValue = dataValueToken->stringValue;
				rcstring_retain(varValue->stringValue);
			}

			dat_nextData(interpreter);
		}
	} while(interpreter->pc->type == TokenComma);

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_SKIP(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SKIP
	++interpreter->pc;

	// skip value
	struct TypedValue skipValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(skipValue.type == ValueTypeError)
		return skipValue.v.errorCode;
	int skip = (int)skipValue.v.floatValue;

	if(interpreter->pass == PassRun)
	{
		while(skip-- > 0)
		{
			if(!interpreter->currentDataValueToken)
				return ErrorOutOfData;
			dat_nextData(interpreter);
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_RESTORE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// RESTORE
	struct Token *tokenRESTORE = interpreter->pc;
	++interpreter->pc;

	// optional jump label
	if(interpreter->pc->type == TokenIdentifier)
	{
		if(interpreter->pass == PassPrepare)
		{
			struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, interpreter->pc->symbolIndex);
			if(!item)
				return ErrorUndefinedLabel;
			tokenRESTORE->jumpToken = item->token;
		}
		else if(interpreter->pass == PassRun)
		{
			// find DATA after label
			dat_restoreData(interpreter, tokenRESTORE->jumpToken);
		}
		++interpreter->pc;
	}
	else if(interpreter->pass == PassRun)
	{
		// restore to first DATA
		dat_restoreData(interpreter, NULL);
	}

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
#include <assert.h>
#include <string.h>

enum ErrorCode cmd_LOAD(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt && !interpreter->thumbnail)
		return ErrorNotAllowedInInterrupt;

	// LOAD
	struct Token *startPc = interpreter->pc;
	++interpreter->pc;

	// file value
	struct TypedValue fileValue = itp_evaluateNumericExpression(core, 0, MAX_ENTRIES - 1);
	if(fileValue.type == ValueTypeError)
		return fileValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// address value
	struct TypedValue addressValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(addressValue.type == ValueTypeError)
		return addressValue.v.errorCode;

	int maxLength = 0;
	int offset = 0;
	if(interpreter->pc->type == TokenComma)
	{
		++interpreter->pc;

		// max length value
		struct TypedValue maxLengthValue = itp_evaluateNumericExpression(core, 0, DATA_SIZE);
		if(maxLengthValue.type == ValueTypeError)
			return maxLengthValue.v.errorCode;
		maxLength = maxLengthValue.v.floatValue;

		if(interpreter->pc->type == TokenComma)
		{
			++interpreter->pc;

			// offset value
			struct TypedValue offsetValue = itp_evaluateNumericExpression(core, 0, DATA_SIZE);
			if(offsetValue.type == ValueTypeError)
				return offsetValue.v.errorCode;
			offset = offsetValue.v.floatValue;
		}
	}

	if(interpreter->pass == PassRun)
	{
		bool pokeFailed = false;
		bool ready =
			disk_loadFile(core, fileValue.v.floatValue, addressValue.v.floatValue, maxLength, offset, &pokeFailed);
		if(pokeFailed)
			return ErrorIllegalMemoryAccess;

		interpreter->exitEvaluation = true;
		if(!ready)
		{
			// disk not ready
			interpreter->pc = startPc;
			interpreter->state = StateWaitForDisk;
			return ErrorNone;
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_SAVE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt)
		return ErrorNotAllowedInInterrupt;

	// SAVE
	struct Token *startPc = interpreter->pc;
	++interpreter->pc;

	// file value
	struct TypedValue fileValue = itp_evaluateNumericExpression(core, 0, MAX_ENTRIES - 1);
	if(fileValue.type == ValueTypeError)
		return fileValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// comment value
	struct TypedValue commentValue = itp_evaluateExpression(core, TypeClassString);
	if(commentValue.type == ValueTypeError)
		return commentValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// address value
	struct TypedValue addressValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(addressValue.type == ValueTypeError)
		return addressValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// length value
	struct TypedValue lengthValue = itp_evaluateNumericExpression(core, 1, DATA_SIZE);
	if(lengthValue.type == ValueTypeError)
		return lengthValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int address = addressValue.v.floatValue;
		int length = lengthValue.v.floatValue;
		if(address + length > VM_SIZE)
		{
			return ErrorIllegalMemoryAccess;
		}
		bool ready = disk_saveFile(core, fileValue.v.floatValue, commentValue.v.stringValue->chars, address, length);
		rcstring_release(commentValue.v.stringValue);

		interpreter->exitEvaluation = true;
		if(!ready)
		{
			// disk not ready
			interpreter->pc = startPc;
			interpreter->state = StateWaitForDisk;
			return ErrorNone;
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_FILES(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt)
		return ErrorNotAllowedInInterrupt;

	// FILES
	struct Token *startPc = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassRun)
	{
		bool ready = disk_prepare(core);

		interpreter->exitEvaluation = true;
		if(!ready)
		{
			// disk not ready
			interpreter->pc = startPc;
			interpreter->state = StateWaitForDisk;
			return ErrorNone;
		}
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_FILE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// FILE$
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// file value
	struct TypedValue fileValue = itp_evaluateNumericExpression(core, 0, MAX_ENTRIES - 1);
	if(fileValue.type == ValueTypeError)
		return fileValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeString;

	if(interpreter->pass == PassRun)
	{
		if(core->diskDrive->dataManager.data == NULL)
			return val_makeError(ErrorDirectoryNotLoaded);

		int index = fileValue.v.floatValue;
		struct DataEntry *entry = &core->diskDrive->dataManager.entries[index];

		size_t len = strlen(entry->comment);
		resultValue.v.stringValue = rcstring_new(entry->comment, len);
		rcstring_retain(resultValue.v.stringValue);
		interpreter->cycles += len;
	}
	return resultValue;
}

struct TypedValue fnc_FSIZE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// FSIZE
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// file value
	struct TypedValue fileValue = itp_evaluateNumericExpression(core, 0, MAX_ENTRIES - 1);
	if(fileValue.type == ValueTypeError)
		return fileValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		if(core->diskDrive->dataManager.data == NULL)
			return val_makeError(ErrorDirectoryNotLoaded);

		int index = fileValue.v.floatValue;
		struct DataEntry *entry = &core->diskDrive->dataManager.entries[index];

		resultValue.v.floatValue = entry->length;
	}
	return resultValue;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>

extern bool fake_shown, fake_safe;
extern int fake_width, fake_height, fake_left, fake_right, fake_top, fake_bottom;

enum ErrorCode cmd_KEYBOARD(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// KEYBOARD
	++interpreter->pc;

	// ON/OFF
	enum TokenType type = interpreter->pc->type;
	if(type != TokenON && type != TokenOFF)
		return ErrorSyntax;
	++interpreter->pc;

	if(interpreter->pass == PassRun && !interpreter->thumbnail)
	{
		core->machine->ioRegisters.status.keyboardVisible = (type == TokenON);
#if SIMULATED_KEYBOARD
		interpreter->simulatedKeyboardOn = (type == TokenON);
		core->machine->ioRegisters.keyboardHeight = (type == TokenON) ? 154 : 0;
#endif
		delegate_controlsDidChange(core);
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_KEYBOARD(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// KEYBOARD
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		value.v.floatValue = core->machine->ioRegisters.keyboardHeight;
	}
	return value;
}

struct TypedValue fnc_TOUCH(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// TOUCH
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		value.v.floatValue = core->machine->ioRegisters.status.touch ? BAS_TRUE : BAS_FALSE;
	}
	return value;
}

struct TypedValue fnc_TAP(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// TAP
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		value.v.floatValue = itp_readTap(core) ? BAS_TRUE : BAS_FALSE;
	}
	return value;
}

struct TypedValue fnc_TOUCH_X_Y(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// TOUCH.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		if(type == TokenTOUCHX)
		{
			value.v.floatValue = core->machine->ioRegisters.touchX;
		}
		else if(type == TokenTOUCHY)
		{
			value.v.floatValue = core->machine->ioRegisters.touchY;
		}
		else
		{
			assert(0);
		}
	}
	return value;
}

struct TypedValue fnc_SHOWN(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SHOWN.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		if(type == TokenSHOWNW)
		{
			value.v.floatValue = fake_shown ? fake_width : core->machine->ioRegisters.shown.width;
		}
		else if(type == TokenSHOWNH)
		{
			value.v.floatValue = fake_shown ? fake_height : core->machine->ioRegisters.shown.height;
		}
		else
		{
			assert(0);
		}
	}
	return value;
}

struct TypedValue fnc_SAFE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SAFE.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		if(type == TokenSAFEL)
		{
			value.v.floatValue = fake_safe ? fake_left : core->machine->ioRegisters.safe.left;
		}
		else if(type == TokenSAFET)
		{
			value.v.floatValue = fake_safe ? fake_top : core->machine->ioRegisters.safe.top;
		}
		else if(type == TokenSAFER)
		{
			value.v.floatValue = fake_safe ? fake_right : core->machine->ioRegisters.safe.right;
		}
		else if(type == TokenSAFEB)
		{
			value.v.floatValue = fake_safe ? fake_bottom : core->machine->ioRegisters.safe.bottom;
		}
		else
		{
			assert(0);
		}
	}
	return value;
}

struct TypedValue fnc_TOUCH_PX_PY(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// TOUCH.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		if(type == TokenTOUCHPX)
		{
			value.v.floatValue = core->machine->ioRegisters.pressedX;
		}
		else if(type == TokenTOUCHPY)
		{
			value.v.floatValue = core->machine->ioRegisters.pressedY;
		}
		else
		{
			assert(0);
		}
	}
	return value;
}

struct TypedValue fnc_TOUCH_TAP_DRAG_LONG_CHANGE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// TOUCH.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		if(type == TokenTOUCHTAP)
		{
			value.v.floatValue = core->machine->ioRegisters.status.touchTap ? BAS_TRUE : BAS_FALSE;
		}
		else if(type == TokenTOUCHDRAG)
		{
			value.v.floatValue = core->machine->ioRegisters.status.touchDrag ? BAS_TRUE : BAS_FALSE;
		}
		else if(type == TokenTOUCHLONG)
		{
			value.v.floatValue = core->machine->ioRegisters.status.touchLong ? BAS_TRUE : BAS_FALSE;
		}
		else if(type == TokenTOUCHCHANGE)
		{
			value.v.floatValue = core->machine->ioRegisters.status.touchChange ? BAS_TRUE : BAS_FALSE;
		}
		else
		{
			assert(0);
		}
	}
	return value;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#define _USE_MATH_DEFINES
#ifndef __USE_MISC
#define __USE_MISC
#endif

#include <assert.h>
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct TypedValue fnc_math0(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// function
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		switch(type)
		{
		case TokenPI:
			value.v.floatValue = 3.14159265358979323846264338327950288;
			break;

		default:
			assert(0);
			break;
		}
	}
	return value;
}

struct TypedValue fnc_math1(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// function
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// expression
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		switch(type)
		{
		case TokenABS:
			value.v.floatValue = fabsf(xValue.v.floatValue);
			break;

		case TokenCOS:
			value.v.floatValue = cosf(xValue.v.floatValue * M_PI * 2);
			break;

		case TokenEXP:
			value.v.floatValue = expf(xValue.v.floatValue);
			break;

		case TokenINT:
			value.v.floatValue = floorf(xValue.v.floatValue);
			break;

		case TokenLOG:
			if(xValue.v.floatValue <= 0)
				return val_makeError(ErrorInvalidParameter);
			value.v.floatValue = logf(xValue.v.floatValue);
			break;

		case TokenSGN:
			value.v.floatValue = (xValue.v.floatValue > 0) ? 1 : (xValue.v.floatValue < 0) ? BAS_TRUE : BAS_FALSE;
			break;

		case TokenSIN:
			value.v.floatValue = -sinf(xValue.v.floatValue * M_PI * 2);
			break;

		case TokenSQR:
			if(xValue.v.floatValue < 0)
				return val_makeError(ErrorInvalidParameter);
			value.v.floatValue = sqrtf(xValue.v.floatValue);
			break;

		case TokenTAN:
			value.v.floatValue = tanf(xValue.v.floatValue * M_PI * 2);
			break;

		case TokenCEIL:
			value.v.floatValue = ceilf(xValue.v.floatValue);
			break;

		case TokenFLOOR:
			value.v.floatValue = floorf(xValue.v.floatValue);
			break;

		default:
			assert(0);
			break;
		}
	}
	return value;
}

struct TypedValue fnc_math2(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// function
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// x expression
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// y expression
	struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(yValue.type == ValueTypeError)
		return yValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		float x = xValue.v.floatValue;
		float y = yValue.v.floatValue;

		switch(type)
		{
		case TokenMAX:
			value.v.floatValue = (x > y) ? x : y;
			break;

		case TokenMIN:
			value.v.floatValue = (x < y) ? x : y;
			break;

		case TokenATAN:
			value.v.floatValue = -atan2f(y, x) / M_PI / 2;
			break;

		default:
			assert(0);
			break;
		}
	}
	return value;
}

struct TypedValue fnc_math3(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// function
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// x expression
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// y expression
	struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(yValue.type == ValueTypeError)
		return yValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// z expression
	struct TypedValue zValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(zValue.type == ValueTypeError)
		return zValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		float x = xValue.v.floatValue;
		float y = yValue.v.floatValue;
		float z = zValue.v.floatValue;

		switch(type)
		{
		case TokenCLAMP:
			value.v.floatValue = (x < y) ? y : (x > z) ? z : x;
			break;

		case TokenLERP:
			value.v.floatValue = x + (y - x) * z;
			break;

		default:
			assert(0);
			break;
		}
	}
	return value;
}

float easeOutBounce(float x)
{

	if(x < 1 / 2.75)
		return (7.5625 * x * x);
	if(x < 2 / 2.75)
	{
		x = x - (1.5 / 2.75);
		return (7.5625 * x * x + 0.75);
	}
	else if(x < 2.5 / 2.75)
	{
		x = x - (2.25 / 2.75);
		return (7.5625 * x * x + 0.9375);
	}
	x = x - (2.625 / 2.75);
	return (7.5625 * x * x + 0.984375);
}

float easeInBounce(float x)
{
	return 1 - easeOutBounce(1 - x);
}

float easeInOutBounce(float x)
{
	return x < 0.5 ? (1 - easeOutBounce(1 - 2 * x)) / 2 : (1 + easeOutBounce(2 * x - 1)) / 2;
}

struct TypedValue fnc_EASE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// function
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// easing value
	struct TypedValue easing = itp_evaluateNumericExpression(core, 0, 9);
	if(easing.type == ValueTypeError)
		return easing;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// inout value
	struct TypedValue inout = itp_evaluateNumericExpression(core, -1, 1);
	if(inout.type == ValueTypeError)
		return inout;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// x expression
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	int e = (int)easing.v.floatValue;
	int io = (int)inout.v.floatValue;
	float x = xValue.v.floatValue;
	float v;

	x = x > 1.0f ? 1.0f : x < 0.0f ? 0.0f : x;

	const float c1 = 1.70158;
	const float c2 = c1 * 1.525;
	const float c3 = c1 + 1;
	const float c4 = (2 * M_PI) / 3;
	const float c5 = (2 * M_PI) / 4.5;

	// linear
	if(e == 0)
		v = xValue.v.floatValue;

	// sine
	else if(e == 1 && io < 0)
		v = 1 - cosf((x * M_PI) / 2);
	else if(e == 1 && io == 0)
		v = -(cosf(M_PI * x) - 1) / 2;
	else if(e == 1 && io > 0)
		v = sinf((x * M_PI) / 2);

	// quad
	else if(e == 2 && io < 0)
		v = x * x;
	else if(e == 2 && io == 0)
		v = x < 0.5 ? 2 * x * x : 1 - pow(-2 * x + 2, 2) / 2;
	else if(e == 2 && io > 0)
		v = 1 - (1 - x) * (1 - x);

	// cubic
	else if(e == 3 && io < 0)
		v = x * x * x;
	else if(e == 3 && io == 0)
		v = x < 0.5 ? 4 * x * x * x : 1 - pow(-2 * x + 2, 3) / 2;
	else if(e == 3 && io > 0)
		v = 1 - pow(1 - x, 3);

	// quart
	else if(e == 4 && io < 0)
		v = x * x * x * x;
	else if(e == 4 && io == 0)
		v = x < 0.5 ? 8 * x * x * x * x : 1 - pow(-2 * x + 2, 4) / 2;
	else if(e == 4 && io > 0)
		v = 1 - pow(1 - x, 4);

	// quint
	else if(e == 5 && io < 0)
		v = x * x * x * x * x;
	else if(e == 5 && io == 0)
		v = x < 0.5 ? 16 * x * x * x * x * x : 1 - pow(-2 * x + 2, 5) / 2;
	else if(e == 5 && io > 0)
		v = 1 - pow(1 - x, 5);

	// circ
	else if(e == 6 && io < 0)
		v = 1 - sqrt(1 - pow(x, 2));
	else if(e == 6 && io == 0)
		v = x < 0.5 ? (1 - sqrt(1 - pow(2 * x, 2))) / 2 : (sqrt(1 - pow(-2 * x + 2, 2)) + 1) / 2;
	else if(e == 6 && io > 0)
		v = sqrt(1 - pow(x - 1, 2));

	// back
	else if(e == 7 && io < 0)
		v = c3 * x * x * x - c1 * x * x;
	else if(e == 7 && io == 0)
		v = x < 0.5 ? (pow(2 * x, 2) * ((c2 + 1) * 2 * x - c2)) / 2
					: (pow(2 * x - 2, 2) * ((c2 + 1) * (x * 2 - 2) + c2) + 2) / 2;
	else if(e == 7 && io > 0)
		v = 1 + c3 * pow(x - 1, 3) + c1 * pow(x - 1, 2);

	// elastic
	else if(e == 8 && io < 0)
		v = x == 0 ? 0 : x == 1 ? 1 : -pow(2, 10 * x - 10) * sinf((x * 10 - 10.75) * c4);
	else if(e == 8 && io == 0)
		v = x == 0 ? 0
		: x == 1   ? 1
		: x < 0.5  ? -(pow(2, 20 * x - 10) * sinf((20 * x - 11.125) * c5)) / 2
				   : (pow(2, -20 * x + 10) * sinf((20 * x - 11.125) * c5)) / 2 + 1;
	else if(e == 8 && io > 0)
		v = x == 0 ? 0 : x == 1 ? 1 : pow(2, -10 * x) * sinf((x * 10 - 0.75) * c4) + 1;

	// bounce
	else if(e == 9 && io < 0)
		v = easeInBounce(x);
	else if(e == 9 && io == 0)
		v = easeInOutBounce(x);
	else if(e == 9 && io > 0)
		v = easeOutBounce(x);

	else
		v = xValue.v.floatValue;

	struct TypedValue value;
	value.type = ValueTypeFloat;
	value.v.floatValue = v;

	return value;
}

struct TypedValue validateRandomSeedAddr(struct Core *core, struct TypedValue value, int *addr)
{
	*addr = (int)value.v.floatValue;

	// testing readind and writing the 16 bytes needed by the pcg seed
	for(int i = 0; i < sizeof(pcg32_random_t); ++i)
	{
		int test = machine_peek(core, *addr + i);
		if(test < 0)
			return val_makeError(ErrorIllegalMemoryAccess);
		if(!machine_poke(core, *addr, test))
			return val_makeError(ErrorIllegalMemoryAccess);
	}

	// pcg do not work when zero seeded
	enum ErrorCode errorCode;
	int32_t test = machine_peek_long(core, *addr, &errorCode);
	if(test == 0)
		return val_makeError(ErrorRandAddressNotSeeded);

	struct TypedValue result;
	result.type = ValueTypeNull;
	return result;
}

void storePersistentRandomSeed(struct Core *core, int addr)
{
	if(addr >= 0x0e000 && addr + sizeof(pcg32_random_t) < 0x0fb00)
	{
		if(!core->machineInternals->hasAccessedPersistent)
		{
			delegate_persistentRamWillAccess(core, core->machine->persistentRam, PERSISTENT_RAM_SIZE);
			core->machineInternals->hasAccessedPersistent = true;
		}
	}
}

enum ErrorCode cmd_RANDOMIZE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// RANDOMIZE
	++interpreter->pc;

	struct TypedValue yValue;
	yValue.type = ValueTypeNull;

	int addr=0;
	bool custom_rng = false;
	pcg32_random_t *rng = &interpreter->defaultRng;

	// RANDOMIZE seed
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue.v.errorCode;
	// XXX: if (xValue.type != ValueTypeNull)

	// RANDOMIZE seed [,]
	if(interpreter->pc->type == TokenComma && !core->interpreter->compat)
	{
		++interpreter->pc;

		// RANDOMIZE seed [, addr]
		yValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(yValue.type == ValueTypeError)
			return yValue.v.errorCode;

		if(interpreter->pass == PassRun)
		{
			struct TypedValue valid = validateRandomSeedAddr(core, yValue, &addr);
			if(valid.type == ValueTypeError && valid.v.errorCode != ErrorRandAddressNotSeeded)
				return valid.v.errorCode;
			rng = (pcg32_random_t *)(((uint8_t *)core->machine) + addr);
			custom_rng = true;
		}
	}

	if(interpreter->pass == PassRun)
	{
		if(interpreter->compat)
			interpreter->seed = xValue.v.floatValue;
		else
		{
			pcg32_srandom_r(rng, (uint32_t)xValue.v.floatValue, (intptr_t)rng);

			if(custom_rng)
				storePersistentRandomSeed(core, addr);
		}
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_RND(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// RND
	++interpreter->pc;

	struct TypedValue xValue;
	xValue.type = ValueTypeNull;
	pcg32_random_t *rng = &interpreter->defaultRng;
	bool custom_rng = false;
	int addr;
	if(interpreter->pc->type == TokenBracketOpen)
	{
		// RND(
		++interpreter->pc;

		// RND(bound
		xValue = itp_evaluateOptionalExpression(core, TypeClassNumeric);
		if(xValue.type == ValueTypeError)
			return xValue;

		// RND(bound [,]
		if(interpreter->pc->type == TokenComma && !core->interpreter->compat)
		{
			++interpreter->pc;

			// RND(bound [, addr]
			struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
			if(yValue.type == ValueTypeError)
				return yValue;

			if(interpreter->pass == PassRun)
			{
				struct TypedValue valid = validateRandomSeedAddr(core, yValue, &addr);
				if(valid.type == ValueTypeError)
					return valid;
				rng = (pcg32_random_t *)(((uint8_t *)core->machine) + addr);
				custom_rng = true;
			}
		}

		// RND(bound)
		// RND(bound [, addr])
		if(interpreter->pc->type != TokenBracketClose)
			return val_makeError(ErrorSyntax);
		++interpreter->pc;
	}

	// RND [addr]
	if(interpreter->pc->type == TokenFloat || interpreter->pc->type == TokenIdentifier)
	{
		struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);

		if(interpreter->pass == PassRun)
		{
			struct TypedValue valid = validateRandomSeedAddr(core, yValue, &addr);
			if(valid.type == ValueTypeError)
				return valid;
			rng = (pcg32_random_t *)(((uint8_t *)core->machine) + addr);
			custom_rng = true;
		}
	}

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		if(core->interpreter->compat)
		{
			int seed = (1140671485 * interpreter->seed + 12820163) & 0xFFFFFF;
			interpreter->seed = seed;
			float rnd = seed / (float)0x1000000;

			if(xValue.type != ValueTypeNull && xValue.v.floatValue >= 0)
			{
				// integer 0...x
				value.v.floatValue = floorf(rnd * (xValue.v.floatValue + 1));
			}
			else
			{
				// float 0..<1
				value.v.floatValue = rnd;
			}
		}
		else
		{
			if(xValue.type == ValueTypeNull)
			{
				value.v.floatValue = (float)ldexp(pcg32_random_r(rng), -32);
			}
			else
			{
				value.v.floatValue = (float)pcg32_boundedrand_r(rng, (uint32_t)xValue.v.floatValue + 1);
			}

			if(custom_rng)
				storePersistentRandomSeed(core, addr);
		}
	}
	return value;
}

enum ErrorCode cmd_ADD(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// ADD
	++interpreter->pc;

	enum ErrorCode errorCode = ErrorNone;

	// Variable
	enum ValueType valueType = ValueTypeNull;
	union Value *varValue = itp_readVariable(core, &valueType, &errorCode, false);
	if(!varValue)
		return errorCode;
	if(valueType != ValueTypeFloat)
		return ErrorTypeMismatch;

	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// n vale
	struct TypedValue nValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	bool hasRange = false;
	float base = 0;
	float top = 0;

	if(interpreter->pc->type == TokenComma)
	{
		// comma
		++interpreter->pc;

		// base value
		struct TypedValue baseValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(baseValue.type == ValueTypeError)
			return baseValue.v.errorCode;
		base = baseValue.v.floatValue;

		// TO
		if(interpreter->pc->type != TokenTO)
			return ErrorSyntax;
		++interpreter->pc;

		// top value
		struct TypedValue topValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(topValue.type == ValueTypeError)
			return topValue.v.errorCode;
		top = topValue.v.floatValue;

		hasRange = true;
	}

	if(interpreter->pass == PassRun)
	{
		varValue->floatValue += nValue.v.floatValue;
		if(hasRange)
		{
			if(varValue->floatValue < base)
				varValue->floatValue = top;
			if(varValue->floatValue > top)
				varValue->floatValue = base;
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_INC_DEC(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// INC/DEC
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	enum ErrorCode errorCode = ErrorNone;

	// Variable
	enum ValueType valueType = ValueTypeNull;
	union Value *varValue = itp_readVariable(core, &valueType, &errorCode, false);
	if(!varValue)
		return errorCode;
	if(valueType != ValueTypeFloat)
		return ErrorTypeMismatch;

	if(interpreter->pass == PassRun)
	{
		switch(type)
		{
		case TokenINC:
			++varValue->floatValue;
			break;

		case TokenDEC:
			--varValue->floatValue;
			break;

		default:
			assert(0);
			break;
		}
	}

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>

struct TypedValue fnc_PEEK(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// PEEK/W/L
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// expression
	struct TypedValue addressValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(addressValue.type == ValueTypeError)
		return addressValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		switch(type)
		{
		case TokenPEEK: {
			int peek = machine_peek(core, addressValue.v.floatValue);
			if(peek == -1)
				return val_makeError(ErrorIllegalMemoryAccess);
			resultValue.v.floatValue = peek;
			break;
		}

		case TokenPEEKW: {
			enum ErrorCode errorCode;
			int16_t peek = machine_peek_short(core, addressValue.v.floatValue, &errorCode);
			if(errorCode > 0)
				return val_makeError(ErrorIllegalMemoryAccess);

			resultValue.v.floatValue = (float)peek;
			break;
		}

		case TokenPEEKL: {
			enum ErrorCode errorCode;
			int32_t peek = machine_peek_long(core, addressValue.v.floatValue, &errorCode);
			if(errorCode > 0)
				return val_makeError(ErrorIllegalMemoryAccess);
			resultValue.v.floatValue = (float)peek;
			break;
		}

		default:
			assert(0);
		}
	}
	return resultValue;
}

enum ErrorCode cmd_POKE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// POKE/W/L
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// address value
	struct TypedValue addressValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(addressValue.type == ValueTypeError)
		return addressValue.v.errorCode;

	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// poke vale
	struct TypedValue pokeValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(pokeValue.type == ValueTypeError)
		return pokeValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		switch(type)
		{
		case TokenPOKE: {
			bool poke = machine_poke(core, addressValue.v.floatValue, pokeValue.v.floatValue);
			if(!poke)
				return ErrorIllegalMemoryAccess;
			break;
		}

		case TokenPOKEW: {
			int16_t value = (int16_t)pokeValue.v.floatValue;
			bool poke = machine_poke_short(core, addressValue.v.floatValue, value);
			if(!poke)
				return ErrorIllegalMemoryAccess;
			break;
		}

		case TokenPOKEL: {
			int32_t value = (int32_t)pokeValue.v.floatValue;
			bool poke = machine_poke_long(core, addressValue.v.floatValue, value);
			if(!poke)
				return ErrorIllegalMemoryAccess;
			break;
		}

		default:
			assert(0);
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_FILL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// FILL
	++interpreter->pc;

	// start value
	struct TypedValue startValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(startValue.type == ValueTypeError)
		return startValue.v.errorCode;

	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// length value
	struct TypedValue lengthValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(lengthValue.type == ValueTypeError)
		return lengthValue.v.errorCode;

	int fill = 0;
	if(interpreter->pc->type == TokenComma)
	{
		++interpreter->pc;

		// fill value
		struct TypedValue fillValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(fillValue.type == ValueTypeError)
			return fillValue.v.errorCode;
		fill = fillValue.v.floatValue;
	}

	if(interpreter->pass == PassRun)
	{
		int start = startValue.v.floatValue;
		int length = lengthValue.v.floatValue;
		for(int i = 0; i < length; i++)
		{
			bool poke = machine_poke(core, start + i, fill);
			if(!poke)
				return ErrorIllegalMemoryAccess;
		}
		interpreter->cycles += length;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_COPY(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// COPY
	++interpreter->pc;

	// source value
	struct TypedValue sourceValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(sourceValue.type == ValueTypeError)
		return sourceValue.v.errorCode;

	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// length value
	struct TypedValue lengthValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(lengthValue.type == ValueTypeError)
		return lengthValue.v.errorCode;

	if(interpreter->pc->type != TokenTO)
		return ErrorSyntax;
	++interpreter->pc;

	// destination value
	struct TypedValue destinationValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(destinationValue.type == ValueTypeError)
		return destinationValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int source = sourceValue.v.floatValue;
		int length = lengthValue.v.floatValue;
		int destination = destinationValue.v.floatValue;
		if(source < destination)
		{
			for(int i = length - 1; i >= 0; i--)
			{
				int peek = machine_peek(core, source + i);
				if(peek == -1)
					return ErrorIllegalMemoryAccess;
				bool poke = machine_poke(core, destination + i, peek);
				if(!poke)
					return ErrorIllegalMemoryAccess;
			}
		}
		else if(source > destination)
		{
			for(int i = 0; i < length; i++)
			{
				int peek = machine_peek(core, source + i);
				if(peek == -1)
					return ErrorIllegalMemoryAccess;
				bool poke = machine_poke(core, destination + i, peek);
				if(!poke)
					return ErrorIllegalMemoryAccess;
			}
		}
		interpreter->cycles += length;
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_ROM_SIZE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// ROM/SIZE
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// index expression
	struct TypedValue indexValue = itp_evaluateNumericExpression(core, 0, MAX_ENTRIES - 1);
	if(indexValue.type == ValueTypeError)
		return indexValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		int index = indexValue.v.floatValue;
		if(type == TokenSIZE)
		{
			value.v.floatValue = interpreter->romDataManager.entries[index].length;
		}
		else
		{
			value.v.floatValue = interpreter->romDataManager.entries[index].start + 0x10000;
		}
	}
	return value;
}

enum ErrorCode cmd_ROL_ROR(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// ROL/ROR
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// address value
	struct TypedValue addressValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(addressValue.type == ValueTypeError)
		return addressValue.v.errorCode;

	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// n vale
	struct TypedValue nValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int value = machine_peek(core, addressValue.v.floatValue);
		if(value == -1)
			return ErrorIllegalMemoryAccess;

		int n = (int)nValue.v.floatValue;
		if(type == TokenROR)
		{
			n = -n;
		}
		n &= 0x07;

		value = value << n;
		value = value | (value >> 8);

		bool poke = machine_poke(core, addressValue.v.floatValue, value);
		if(!poke)
			return ErrorIllegalMemoryAccess;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_DMA_COPY(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	int base_addr = 0;

	// DMA
	++interpreter->pc;

	// DMA COPY
	if(interpreter->pc->type != TokenCOPY)
		return ErrorSyntax;
	++interpreter->pc;

	// DMA COPY ROM
	if(interpreter->pc->type == TokenROM)
	{
		++interpreter->pc;
		base_addr = 0x10000;
	}

	if(interpreter->pass == PassRun)
	{
		if(interpreter->mode != ModeInterrupt)
			return ErrorNotAllowedOutsideOfInterrupt;

		int source = core->machine->dmaRegisters.src_addr + base_addr;
		int destination = core->machine->dmaRegisters.dst_addr;
		int length = core->machine->dmaRegisters.bytes_count;
		if(source < destination)
		{
			for(int i = length - 1; i >= 0; i--)
			{
				int peek = machine_peek(core, source + i);
				if(peek == -1)
					return ErrorIllegalMemoryAccess;
				bool poke = machine_poke(core, destination + i, peek);
				if(!poke)
					return ErrorIllegalMemoryAccess;
			}
		}
		else if(source > destination)
		{
			for(int i = 0; i < length; i++)
			{
				int peek = machine_peek(core, source + i);
				if(peek == -1)
					return ErrorIllegalMemoryAccess;
				bool poke = machine_poke(core, destination + i, peek);
				if(!poke)
					return ErrorIllegalMemoryAccess;
			}
		}
		interpreter->cycles += (length + 31) / 32;
	}

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.



enum ErrorCode cmd_PARTICLE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	struct ParticlesLib *lib = &interpreter->particlesLib;

	// PARTICLE
	++interpreter->pc;

	// PARTICLE OFF
	if(interpreter->pc->type == TokenOFF)
	{
		++interpreter->pc;

		prtclib_clear(core, lib);
		return itp_endOfCommand(interpreter);
	}

	// PARTICLE <NUM>
	// PARTICLE <APPAREANCE>
	struct TypedValue nValue = itp_evaluateExpression(core, TypeClassNumeric);

	if(interpreter->pc->type == TokenComma)
	{
		// PARTICLE <NUM>
		if(core->interpreter->pass == PassPrepare && nValue.type != ValueTypeFloat)
			return ErrorTypeMismatch;
		else if(core->interpreter->pass == PassRun &&
			((int)nValue.v.floatValue < 0 || (int)nValue.v.floatValue > NUM_SPRITES - 1))
			return ErrorInvalidParameter;

		++interpreter->pc;

		// PARTICLE <NUM>,<COUNT>
		struct TypedValue cValue = itp_evaluateNumericExpression(core, 0, NUM_SPRITES);
		if(cValue.type == ValueTypeError)
			return cValue.v.errorCode;

		// PARTICLE <NUM>,<COUNT> AT
		if(interpreter->pc->type != TokenAT)
			return ErrorSyntax;
		++interpreter->pc;

		// PARTICLE <NUM>,<COUNT> AT <ADDR>
		struct TypedValue aValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(aValue.type == ValueTypeError)
			return aValue.v.errorCode;

		// TODO: check if last particle is out of RAM

		if(interpreter->pass == PassRun)
			prtclib_setupPool(lib, (int)nValue.v.floatValue, (int)cValue.v.floatValue, (int)aValue.v.floatValue);
	}
	else
		return ErrorSyntax;

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_EMITTER(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	struct ParticlesLib *lib = &interpreter->particlesLib;

	// EMITTER
	++interpreter->pc;

	// EMITTER <COUNT>
	// EMITTER <SPAWNER>
	struct TypedValue nValue = itp_evaluateExpression(core, TypeClassNumeric);

	if(interpreter->pc->type == TokenAT)
	{
		// EMITTER <COUNT>
		if(core->interpreter->pass == PassPrepare && nValue.type != ValueTypeFloat)
			return ErrorTypeMismatch;
		else if(core->interpreter->pass == PassRun &&
			((int)nValue.v.floatValue < 0 || (int)nValue.v.floatValue > EMITTER_MAX - 1))
			return ErrorInvalidParameter;

		// EMITTER <COUNT> AT
		if(interpreter->pc->type != TokenAT)
			return ErrorSyntax;
		++interpreter->pc;

		// EMITTER <COUNT> AT <ADDR>
		struct TypedValue aValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(aValue.type == ValueTypeError)
			return aValue.v.errorCode;

		// TODO: check if last particle is out of RAM

		if(interpreter->pass == PassRun)
			prtclib_setupEmitter(lib, (int)nValue.v.floatValue, (int)aValue.v.floatValue);
	}
	else if(interpreter->pc->type == TokenDATA)
	{
		// EMITTER <SPAWNER>
		if(core->interpreter->pass == PassPrepare && nValue.type != ValueTypeFloat)
			return ErrorTypeMismatch;
		else if(core->interpreter->pass == PassRun &&
			((int)nValue.v.floatValue < 0 || (int)nValue.v.floatValue > SPAWNER_MAX - 1))
			return ErrorInvalidParameter;

		// EMITTER <SPAWNER> DATA
		++interpreter->pc;

		// EMITTER <SPAWNER> DATA <LABEL>
		if(interpreter->pc->type != TokenIdentifier)
			return ErrorExpectedLabel;
		struct Token *tk = interpreter->pc;
		++interpreter->pc;

		if(interpreter->pass == PassPrepare)
		{
			struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, tk->symbolIndex);
			if(!item)
				return ErrorUndefinedLabel;
		}
		else if(interpreter->pass == PassRun)
		{
			struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, tk->symbolIndex);

			struct Token *dataToken = dat_reachData(interpreter, item->token);

			prtclib_setSpawnerLabel(lib, (int)nValue.v.floatValue, dataToken);
		}
	}
	else if(interpreter->pc->type == TokenON)
	{
		// EMITTER <SPAWNER>
		if(core->interpreter->pass == PassPrepare && nValue.type != ValueTypeFloat)
			return ErrorTypeMismatch;
		else if(core->interpreter->pass == PassRun &&
			((int)nValue.v.floatValue < 0 || (int)nValue.v.floatValue > SPAWNER_MAX - 1))
			return ErrorInvalidParameter;

		// EMITTER <SPAWNER> ON
		++interpreter->pc;

		// EMITTER <SPAWNER> ON <X>
		struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(xValue.type == ValueTypeError)
			return xValue.v.errorCode;

		// EMITTER <SPAWNER> ON <X>,
		if(interpreter->pc->type != TokenComma)
			return ErrorSyntax;
		++interpreter->pc;

		// EMITTER <SPAWNER> ON <X>,<Y>
		struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(yValue.type == ValueTypeError)
			return yValue.v.errorCode;

		if(interpreter->pass == PassRun)
			prtclib_spawn(lib, (int)nValue.v.floatValue, xValue.v.floatValue, yValue.v.floatValue);
	}
	else if(interpreter->pc->type == TokenOFF)
	{
		// EMITTER <SPAWNER>
		if(core->interpreter->pass == PassPrepare && nValue.type != ValueTypeFloat)
			return ErrorTypeMismatch;
		else if(core->interpreter->pass == PassRun &&
			((int)nValue.v.floatValue < 0 || (int)nValue.v.floatValue > SPAWNER_MAX - 1))
			return ErrorInvalidParameter;

		// EMITTER <SPAWNER> OFF
		++interpreter->pc;

		if(interpreter->pass == PassRun)
			prtclib_stop(lib, (int)nValue.v.floatValue);
	}
	else
		return ErrorSyntax;

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>
#include <stdint.h>

enum ErrorCode cmd_PALETTE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// PALETTE
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_PALETTES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// c0 value
	struct TypedValue c0Value = itp_evaluateOptionalNumericExpression(core, 0, 63);
	if(c0Value.type == ValueTypeError)
		return c0Value.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// c1 value
	struct TypedValue c1Value = itp_evaluateOptionalNumericExpression(core, 0, 63);
	if(c1Value.type == ValueTypeError)
		return c1Value.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// c2 value
	struct TypedValue c2Value = itp_evaluateOptionalNumericExpression(core, 0, 63);
	if(c2Value.type == ValueTypeError)
		return c2Value.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// c3 value
	struct TypedValue c3Value = itp_evaluateOptionalNumericExpression(core, 0, 63);
	if(c3Value.type == ValueTypeError)
		return c3Value.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int n = nValue.v.floatValue;
		uint8_t *palColors = &core->machine->colorRegisters.colors[n * 4];
		if(c0Value.type != ValueTypeNull)
			palColors[0] = c0Value.v.floatValue;
		if(c1Value.type != ValueTypeNull)
			palColors[1] = c1Value.v.floatValue;
		if(c2Value.type != ValueTypeNull)
			palColors[2] = c2Value.v.floatValue;
		if(c3Value.type != ValueTypeNull)
			palColors[3] = c3Value.v.floatValue;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_SCROLL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SCROLL
	++interpreter->pc;

	// bg value
	struct TypedValue bgValue = itp_evaluateNumericExpression(core, 0, 3);
	if(bgValue.type == ValueTypeError)
		return bgValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateOptionalExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateOptionalExpression(core, TypeClassNumeric);
	if(yValue.type == ValueTypeError)
		return yValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		struct VideoRegisters *reg = &core->machine->videoRegisters;
		int bg = bgValue.v.floatValue;
		if(bg == 0)
		{
			int x = (xValue.type == ValueTypeNull) ? (int)reg->scrollAX : (int)xValue.v.floatValue;
			int y = (yValue.type == ValueTypeNull) ? (int)reg->scrollAY : (int)yValue.v.floatValue;
			reg->scrollAX = x & 0xffFF;
			reg->scrollAY = y & 0xffFF;
			// reg->scrollMSB.aX = (x >> 8) & 1;
			// reg->scrollMSB.aY = (y >> 8) & 1;
		}
		else if(bg == 1)
		{
			int x = (xValue.type == ValueTypeNull) ? (int)reg->scrollBX : (int)xValue.v.floatValue;
			int y = (yValue.type == ValueTypeNull) ? (int)reg->scrollBY : (int)yValue.v.floatValue;
			reg->scrollBX = x & 0xffFF;
			reg->scrollBY = y & 0xffFF;
			// reg->scrollMSB.bX = (x >> 8) & 1;
			// reg->scrollMSB.bY = (y >> 8) & 1;
		}
		else if(bg == 2)
		{
			int x = (xValue.type == ValueTypeNull) ? (int)reg->scrollCX : (int)xValue.v.floatValue;
			int y = (yValue.type == ValueTypeNull) ? (int)reg->scrollCY : (int)yValue.v.floatValue;
			reg->scrollCX = x & 0xffFF;
			reg->scrollCY = y & 0xffFF;
			// reg->scrollMSB.cX = (x >> 8) & 1;
			// reg->scrollMSB.cY = (y >> 8) & 1;
		}
		else if(bg == 3)
		{
			int x = (xValue.type == ValueTypeNull) ? (int)reg->scrollDX : (int)xValue.v.floatValue;
			int y = (yValue.type == ValueTypeNull) ? (int)reg->scrollDY : (int)yValue.v.floatValue;
			reg->scrollDX = x & 0xffFF;
			reg->scrollDY = y & 0xffFF;
			// reg->scrollMSB.dX = (x >> 8) & 1;
			// reg->scrollMSB.dY = (y >> 8) & 1;
		}
	}

	return itp_endOfCommand(interpreter);
}

// enum ErrorCode cmd_DISPLAY(struct Core *core)
// {
//     struct Interpreter *interpreter = core->interpreter;

//     // DISPLAY
//     ++interpreter->pc;

//     // obsolete syntax!

//     // atrb value
//     struct TypedValue aValue = itp_evaluateDisplayAttributes(core, core->machine->videoRegisters.attr);
//     if (aValue.type == ValueTypeError) return aValue.v.errorCode;

//     if (interpreter->pass == PassRun)
//     {
//          core->machine->videoRegisters.attr.value = aValue.v.floatValue;
//     }

//     return itp_endOfCommand(interpreter);
// }

enum ErrorCode cmd_SPRITE_VIEW(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SPRITE VIEW
	++interpreter->pc;
	++interpreter->pc;

	// ON/OFF
	enum TokenType type = interpreter->pc->type;
	if(type != TokenON && type != TokenOFF)
		return ErrorSyntax;
	++interpreter->pc;

	if(interpreter->pass == PassRun)
	{
		core->machine->videoRegisters.attr.spritesEnabled = type == TokenON ? 1 : 0;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_BG_VIEW(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// BG VIEW
	++interpreter->pc;
	++interpreter->pc;

	// ON/OFF
	enum TokenType type = interpreter->pc->type;
	if(type != TokenON && type != TokenOFF)
		return ErrorSyntax;
	++interpreter->pc;

	// bg value
	struct TypedValue bgValue = itp_evaluateNumericExpression(core, 0, 3);
	if(bgValue.type == ValueTypeError)
		return bgValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int value = type == TokenON ? 1 : 0;
		if(bgValue.v.floatValue == 0)
		{
			core->machine->videoRegisters.attr.planeAEnabled = value;
		}
		else if(bgValue.v.floatValue == 1)
		{
			core->machine->videoRegisters.attr.planeBEnabled = value;
		}
		else if(bgValue.v.floatValue == 2)
		{
			core->machine->videoRegisters.attr.planeCEnabled = value;
		}
		else if(bgValue.v.floatValue == 3)
		{
			core->machine->videoRegisters.attr.planeDEnabled = value;
		}
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_COLOR(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// COLOR
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// pal expression
	struct TypedValue pValue = itp_evaluateNumericExpression(core, 0, NUM_PALETTES - 1);
	if(pValue.type == ValueTypeError)
		return pValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// pal expression
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, 3);
	if(nValue.type == ValueTypeError)
		return nValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		int p = pValue.v.floatValue;
		int n = nValue.v.floatValue;
		value.v.floatValue = core->machine->colorRegisters.colors[p * 4 + n];
	}
	return value;
}

struct TypedValue fnc_screen0(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// function
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		switch(type)
		{
		case TokenTIMER:
			value.v.floatValue = core->interpreter->timer;
			break;

		case TokenRASTER:
			value.v.floatValue = core->machine->videoRegisters.rasterLine;
			break;

		// case TokenDISPLAY:
		//     // obsolete syntax!
		//     value.v.floatValue = core->machine->videoRegisters.attr.value;
		//     break;

		default:
			assert(0);
			break;
		}
	}
	return value;
}

struct TypedValue fnc_SCROLL_X_Y(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SCROLL.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// bg value
	struct TypedValue bgValue = itp_evaluateNumericExpression(core, 0, 3);
	if(bgValue.type == ValueTypeError)
		return bgValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		int bg = bgValue.v.floatValue;
		struct VideoRegisters *reg = &core->machine->videoRegisters;
		switch(type)
		{
		case TokenSCROLLX:
			if(bg == 0)
			{
				value.v.floatValue = reg->scrollAX; // | (reg->scrollMSB.aX << 8);
			}
			else if(bg == 1)
			{
				value.v.floatValue = reg->scrollBX; // | (reg->scrollMSB.bX << 8);
			}
			else if(bg == 2)
			{
				value.v.floatValue = reg->scrollCX; // | (reg->scrollMSB.cX << 8);
			}
			else if(bg == 3)
			{
				value.v.floatValue = reg->scrollDX; // | (reg->scrollMSB.dX << 8);
			}
			break;

		case TokenSCROLLY:
			if(bg == 0)
			{
				value.v.floatValue = reg->scrollAY; // | (reg->scrollMSB.aY << 8);
			}
			else if(bg == 1)
			{
				value.v.floatValue = reg->scrollBY; // | (reg->scrollMSB.bY << 8);
			}
			else if(bg == 2)
			{
				value.v.floatValue = reg->scrollCY; // | (reg->scrollMSB.cY << 8);
			}
			else if(bg == 3)
			{
				value.v.floatValue = reg->scrollDY; // | (reg->scrollMSB.cY << 8);
			}
			break;

		default:
			assert(0);
			break;
		}
	}
	return value;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>

enum ErrorCode cmd_SPRITE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SPRITE
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_SPRITES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	// comma
	if(interpreter->pc->type == TokenComma)
	{
		++interpreter->pc;

		// x value
		struct TypedValue xValue = itp_evaluateOptionalExpression(core, TypeClassNumeric);
		if(xValue.type == ValueTypeError)
			return xValue.v.errorCode;

		// comma
		if(interpreter->pc->type != TokenComma)
			return ErrorSyntax;
		++interpreter->pc;

		// y value
		struct TypedValue yValue = itp_evaluateOptionalExpression(core, TypeClassNumeric);
		if(yValue.type == ValueTypeError)
			return yValue.v.errorCode;

		// comma
		if(interpreter->pc->type != TokenComma)
			return ErrorSyntax;
		++interpreter->pc;

		// c value
		struct TypedValue cValue = itp_evaluateOptionalNumericExpression(core, 0, NUM_CHARACTERS - 1);
		if(cValue.type == ValueTypeError)
			return cValue.v.errorCode;

		if(interpreter->pass == PassRun)
		{
			// User entry       Saved value
			// ----------------------------
			// 0                0x0
			// 1                0x10        0b_0001_0000
			// 0.9375   *x16    0xf         0b_0000_1111
			// 0.5                          0b_0000_1000
			// 0.25
			// 0.125
			// 0.0625                       0b_0000_0001

			int n = nValue.v.floatValue;
			struct Sprite *sprite = &core->machine->spriteRegisters.sprites[n];
			if(xValue.type != ValueTypeNull)
				sprite->x = (int)((xValue.v.floatValue + SPRITE_OFFSET_X) * 16) & 0x1FFF;
			if(yValue.type != ValueTypeNull)
				sprite->y = (int)((yValue.v.floatValue + SPRITE_OFFSET_Y) * 16) & 0x1FFF;
			if(cValue.type != ValueTypeNull)
				sprite->character = cValue.v.floatValue;
		}
	}
	else
	{
		struct SimpleAttributes attrs;
		enum ErrorCode attrsError = itp_evaluateSimpleAttributes(core, &attrs);
		if(attrsError != ErrorNone)
			return attrsError;

		if(interpreter->pass == PassRun)
		{
			int n = nValue.v.floatValue;
			struct Sprite *sprite = &core->machine->spriteRegisters.sprites[n];

			if(attrs.pal >= 0)
				sprite->attr.palette = attrs.pal;
			if(attrs.flipX >= 0)
				sprite->attr.flipX = attrs.flipX;
			if(attrs.flipY >= 0)
				sprite->attr.flipY = attrs.flipY;
			if(attrs.prio >= 0)
				sprite->attr.priority = attrs.prio;
			if(attrs.size >= 0)
				sprite->attr.size = attrs.size;
		}
	}

	return itp_endOfCommand(interpreter);
}

// TODO: disable
enum ErrorCode cmd_SPRITE_A(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SPRITE.A
	++interpreter->pc;

	// n value
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_SPRITES - 1);
	if(nValue.type == ValueTypeError)
		return nValue.v.errorCode;

	struct Sprite *sprite = NULL;
	if(interpreter->pass == PassRun)
	{
		int n = nValue.v.floatValue;
		sprite = &core->machine->spriteRegisters.sprites[n];
	}

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	union CharacterAttributes attr;
	if(sprite)
	{
		attr = sprite->attr;
	}
	else
	{
		attr.value = 0;
	}

	// attr value
	struct TypedValue aValue = itp_evaluateCharAttributes(core, attr);
	if(aValue.type == ValueTypeError)
		return aValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		sprite->attr.value = aValue.v.floatValue;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_SPRITE_OFF(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SPRITE
	++interpreter->pc;

	// OFF
	if(interpreter->pc->type != TokenOFF)
		return ErrorSyntax;
	++interpreter->pc;

	int from = 0;
	int to = NUM_SPRITES - 1;

	if(!itp_isEndOfCommand(interpreter))
	{
		// from value
		struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_SPRITES - 1);
		if(nValue.type == ValueTypeError)
			return nValue.v.errorCode;
		from = nValue.v.floatValue;
		to = from;

		// TO
		if(interpreter->pc->type == TokenTO)
		{
			++interpreter->pc;

			// to value
			struct TypedValue mValue = itp_evaluateNumericExpression(core, 0, NUM_SPRITES - 1);
			if(mValue.type == ValueTypeError)
				return mValue.v.errorCode;
			to = mValue.v.floatValue;
		}
	}

	if(interpreter->pass == PassRun)
	{
		for(int i = from; i <= to; i++)
		{
			struct Sprite *sprite = &core->machine->spriteRegisters.sprites[i];
			sprite->x = 0;
			sprite->y = 0;
		}
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_SPRITE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SPRITE.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// expression
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_SPRITES - 1);
	if(nValue.type == ValueTypeError)
		return nValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		int n = nValue.v.floatValue;
		struct Sprite *sprite = &core->machine->spriteRegisters.sprites[n];
		switch(type)
		{
		case TokenSPRITEX:
			value.v.floatValue = (float)sprite->x / 16 - SPRITE_OFFSET_X;
			break;

		case TokenSPRITEY:
			value.v.floatValue = (float)sprite->y / 16 - SPRITE_OFFSET_Y;
			break;

		case TokenSPRITEC:
			value.v.floatValue = sprite->character;
			break;

		case TokenSPRITEA:
			value.v.floatValue = sprite->attr.value;
			break;

		default:
			assert(0);
			break;
		}
	}
	return value;
}

struct TypedValue fnc_SPRITE_HIT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SPRITE
	++interpreter->pc;

	// HIT
	if(interpreter->pc->type != TokenHIT)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// sprite number
	struct TypedValue nValue = itp_evaluateNumericExpression(core, 0, NUM_SPRITES - 1);
	if(nValue.type == ValueTypeError)
		return nValue;

	int first = 0;
	int last = NUM_SPRITES - 1;

	// other sprite number
	if(interpreter->pc->type == TokenComma)
	{
		++interpreter->pc;
		struct TypedValue otherValue = itp_evaluateNumericExpression(core, 0, NUM_SPRITES - 1);
		if(otherValue.type == ValueTypeError)
			return otherValue;
		first = otherValue.v.floatValue;
		last = first;

		// last sprite number
		if(interpreter->pc->type == TokenTO)
		{
			++interpreter->pc;
			struct TypedValue lastValue = itp_evaluateNumericExpression(core, 0, NUM_SPRITES - 1);
			if(lastValue.type == ValueTypeError)
				return lastValue;
			last = lastValue.v.floatValue;
		}
	}

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		bool hits = sprlib_checkCollision(&interpreter->spritesLib, nValue.v.floatValue, first, last);
		value.v.floatValue = hits ? BAS_TRUE : BAS_FALSE;
	}

	return value;
}

struct TypedValue fnc_HIT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// HIT
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		value.v.floatValue = interpreter->spritesLib.lastHit;
	}

	return value;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct TypedValue fnc_ASC(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// ASC
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// expression
	struct TypedValue stringValue = itp_evaluateExpression(core, TypeClassString);
	if(stringValue.type == ValueTypeError)
		return stringValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		char ch = stringValue.v.stringValue->chars[0];
		rcstring_release(stringValue.v.stringValue);

		if(ch == 0)
			return val_makeError(ErrorInvalidParameter);
		value.v.floatValue = ch;
	}
	return value;
}

struct TypedValue fnc_BIN_HEX(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// BIN$/HEX$
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// x expression
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue;

	int maxLen = (type == TokenHEX) ? 8 : 16;
	int width = 0;
	if(interpreter->pc->type == TokenComma)
	{
		// comma
		++interpreter->pc;

		// width expression
		struct TypedValue widthValue = itp_evaluateNumericExpression(core, 0, maxLen);
		if(widthValue.type == ValueTypeError)
			return widthValue;
		width = widthValue.v.floatValue;
	}

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeString;

	if(interpreter->pass == PassRun)
	{
		int x = xValue.v.floatValue;
		if(x < 0)
		{
			long int i = pow(16, width > 0 ? width : maxLen) - 1;
			x = (unsigned int)x & i;
		}

		struct RCString *rcstring = rcstring_new(NULL, maxLen);
		if(!rcstring)
			return val_makeError(ErrorOutOfMemory);

		if(type == TokenBIN)
		{
			txtlib_itobin(rcstring->chars, maxLen + 1, width, x);
		}
		else if(type == TokenHEX)
		{
			snprintf(rcstring->chars, maxLen + 1, "%0*X", width, x);
		}
		resultValue.v.stringValue = rcstring;
		interpreter->cycles += maxLen;
	}
	return resultValue;
}

struct TypedValue fnc_CHR(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// CHR$
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// expression
	struct TypedValue numericValue = itp_evaluateNumericExpression(core, 0, 255);
	if(numericValue.type == ValueTypeError)
		return numericValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeString;

	if(interpreter->pass == PassRun)
	{
		char ch = numericValue.v.floatValue;
		struct RCString *rcstring = rcstring_new(&ch, 1);
		if(!rcstring)
			return val_makeError(ErrorOutOfMemory);

		resultValue.v.stringValue = rcstring;
		interpreter->cycles += 1;
	}
	return resultValue;
}

struct TypedValue fnc_INKEY(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// INKEY$
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeString;

	if(interpreter->pass == PassRun)
	{
		char key = core->machine->ioRegisters.key;
		if(key)
		{
			core->machine->ioRegisters.key = 0;

			struct RCString *rcstring = rcstring_new(&key, 1);
			if(!rcstring)
				return val_makeError(ErrorOutOfMemory);

			resultValue.v.stringValue = rcstring;
			interpreter->cycles += 1;
		}
		else
		{
			resultValue.v.stringValue = interpreter->nullString;
			rcstring_retain(resultValue.v.stringValue);
		}
	}
	return resultValue;
}

struct TypedValue fnc_INSTR(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// INSTR
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// string expression
	struct TypedValue stringValue = itp_evaluateExpression(core, TypeClassString);
	if(stringValue.type == ValueTypeError)
		return stringValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// search value
	struct TypedValue searchValue = itp_evaluateExpression(core, TypeClassString);
	if(searchValue.type == ValueTypeError)
		return searchValue;

	int startIndex = 0;
	if(interpreter->pc->type == TokenComma)
	{
		// comma
		++interpreter->pc;

		// number value
		struct TypedValue posValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(posValue.type == ValueTypeError)
			return posValue;

		startIndex = posValue.v.floatValue - 1;
	}

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		char *string = stringValue.v.stringValue->chars;
		char *search = searchValue.v.stringValue->chars;
		size_t stringlen = strlen(string);
		if(startIndex >= stringlen || search[0] == 0)
		{
			resultValue.v.floatValue = 0;
		}
		else
		{
			char *found = strstr(&string[startIndex], search);
			if(found)
			{
				resultValue.v.floatValue = (found - string) + 1;
			}
			else
			{
				resultValue.v.floatValue = 0;
			}
		}
		rcstring_release(stringValue.v.stringValue);
		rcstring_release(searchValue.v.stringValue);
	}
	return resultValue;
}

struct TypedValue fnc_LEFTStr_RIGHTStr(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// LEFT$/RIGHT$
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// expression
	struct TypedValue stringValue = itp_evaluateExpression(core, TypeClassString);
	if(stringValue.type == ValueTypeError)
		return stringValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue numberValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(numberValue.type == ValueTypeError)
		return numberValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeString;

	if(interpreter->pass == PassRun)
	{
		if(numberValue.v.floatValue < 0)
			return val_makeError(ErrorInvalidParameter);

		size_t len = strlen(stringValue.v.stringValue->chars);
		size_t number = numberValue.v.floatValue;

		if(number < len)
		{
			size_t start = (type == TokenLEFTStr) ? 0 : len - number;

			struct RCString *rcstring = rcstring_new(&stringValue.v.stringValue->chars[start], number);
			if(!rcstring)
				return val_makeError(ErrorOutOfMemory);

			resultValue.v.stringValue = rcstring;
			interpreter->cycles += number;
		}
		else
		{
			resultValue.v.stringValue = stringValue.v.stringValue;
			rcstring_retain(resultValue.v.stringValue);
		}
		rcstring_release(stringValue.v.stringValue);
	}
	return resultValue;
}

// TODO: this should be in fnc_math2
struct TypedValue fnc_LEN(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// LEN
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	// expression
	struct TypedValue stringValue = itp_evaluateExpression(core, TypeClassAny);

	// LEN(x
	if(stringValue.type == ValueTypeFloat)
	{
		struct TypedValue xValue = stringValue;

		// LEN(x,
		if(interpreter->pc->type != TokenComma)
			return val_makeError(ErrorSyntax);
		++interpreter->pc;

		// LEN(x,y
		struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(yValue.type == ValueTypeError)
			return yValue;

		// LEN(x,y)
		if(interpreter->pc->type != TokenBracketClose)
			return val_makeError(ErrorSyntax);
		++interpreter->pc;

		if(interpreter->pass == PassRun)
		{
			value.v.floatValue =
				sqrtf(xValue.v.floatValue * xValue.v.floatValue + yValue.v.floatValue * yValue.v.floatValue);
		}
	}

	// LEN($STR)
	// LEN("HELLO")
	else if(stringValue.type == ValueTypeString)
	{
		// bracket close
		if(interpreter->pc->type != TokenBracketClose)
			return val_makeError(ErrorSyntax);
		++interpreter->pc;

		if(interpreter->pass == PassRun)
		{
			value.v.floatValue = strlen(stringValue.v.stringValue->chars);
			rcstring_release(stringValue.v.stringValue);
		}
	}

	else
	{
		value = val_makeError(ErrorSyntax);
	}

	return value;
}

struct TypedValue fnc_MID(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// MID$
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// string expression
	struct TypedValue stringValue = itp_evaluateExpression(core, TypeClassString);
	if(stringValue.type == ValueTypeError)
		return stringValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// position value
	struct TypedValue posValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(posValue.type == ValueTypeError)
		return posValue;

	// comma
	if(interpreter->pc->type != TokenComma)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// number value
	struct TypedValue numberValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(numberValue.type == ValueTypeError)
		return numberValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeString;

	if(interpreter->pass == PassRun)
	{
		if(numberValue.v.floatValue < 0)
			return val_makeError(ErrorInvalidParameter);
		if(posValue.v.floatValue < 1)
			return val_makeError(ErrorInvalidParameter);

		size_t len = strlen(stringValue.v.stringValue->chars);
		size_t index = posValue.v.floatValue - 1;
		size_t number = numberValue.v.floatValue;

		if(index >= len)
		{
			resultValue.v.stringValue = interpreter->nullString;
			rcstring_retain(resultValue.v.stringValue);
		}
		else if(index > 0 || number < len)
		{
			if(index + number > len)
			{
				number = len - index;
			}
			struct RCString *rcstring = rcstring_new(&stringValue.v.stringValue->chars[index], number);
			if(!rcstring)
				return val_makeError(ErrorOutOfMemory);

			resultValue.v.stringValue = rcstring;
			interpreter->cycles += number;
		}
		else
		{
			resultValue.v.stringValue = stringValue.v.stringValue;
			rcstring_retain(resultValue.v.stringValue);
		}

		rcstring_release(stringValue.v.stringValue);
	}
	return resultValue;
}

struct TypedValue fnc_STR(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// STR$
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// expression
	struct TypedValue numericValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(numericValue.type == ValueTypeError)
		return numericValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue resultValue;
	resultValue.type = ValueTypeString;

	if(interpreter->pass == PassRun)
	{
		struct RCString *rcstring = rcstring_new(NULL, 20);
		if(!rcstring)
			return val_makeError(ErrorOutOfMemory);

		snprintf(rcstring->chars, 20, "%0.10g", numericValue.v.floatValue);
		resultValue.v.stringValue = rcstring;
		interpreter->cycles += strlen(rcstring->chars);
	}
	return resultValue;
}

struct TypedValue fnc_VAL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// VAL
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// expression
	struct TypedValue stringValue = itp_evaluateExpression(core, TypeClassString);
	if(stringValue.type == ValueTypeError)
		return stringValue;

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		value.v.floatValue = atof(stringValue.v.stringValue->chars);
		rcstring_release(stringValue.v.stringValue);
	}
	return value;
}

enum ErrorCode cmd_LEFT_RIGHT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// LEFT$/RIGHT$
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return ErrorSyntax;
	++interpreter->pc;

	// variable
	enum ErrorCode errorCode = ErrorNone;
	enum ValueType valueType = ValueTypeNull;
	union Value *varValue = itp_readVariable(core, &valueType, &errorCode, true);
	if(!varValue)
		return errorCode;
	if(valueType != ValueTypeString)
		return ErrorTypeMismatch;

	size_t number = SIZE_MAX;
	if(interpreter->pc->type == TokenComma)
	{
		// comma
		++interpreter->pc;

		// number expression
		struct TypedValue numberValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(numberValue.type == ValueTypeError)
			return numberValue.v.errorCode;
		number = numberValue.v.floatValue;
	}

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return ErrorSyntax;
	++interpreter->pc;

	// equal sign
	if(interpreter->pc->type != TokenEq)
		return ErrorSyntax;
	++interpreter->pc;

	// replace expression
	struct TypedValue replaceValue = itp_evaluateExpression(core, TypeClassString);
	if(replaceValue.type == ValueTypeError)
		return replaceValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		size_t resultLen = strlen(varValue->stringValue->chars);

		struct RCString *resultRCString = varValue->stringValue;
		if(resultRCString->refCount > 1)
		{
			// copy string if shared
			resultRCString = rcstring_new(varValue->stringValue->chars, resultLen);
			rcstring_release(varValue->stringValue);
			varValue->stringValue = resultRCString;
		}

		char *resultString = resultRCString->chars;
		char *replaceString = replaceValue.v.stringValue->chars;
		size_t replaceLen = strlen(replaceString);
		if(number > replaceLen)
		{
			number = replaceLen;
		}
		if(number > resultLen)
		{
			number = resultLen;
		}

		if(type == TokenLEFTStr)
		{
			for(size_t i = 0; i < number; i++)
			{
				resultString[i] = replaceString[i];
			}
		}
		else if(type == TokenRIGHTStr)
		{
			for(size_t i = 0; i < number; i++)
			{
				resultString[resultLen - 1 - i] = replaceString[replaceLen - 1 - i];
			}
		}
		interpreter->cycles += number;

		rcstring_release(replaceValue.v.stringValue);
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_MID(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// MID$
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return ErrorSyntax;
	++interpreter->pc;

	// variable
	enum ErrorCode errorCode = ErrorNone;
	enum ValueType valueType = ValueTypeNull;
	union Value *varValue = itp_readVariable(core, &valueType, &errorCode, true);
	if(!varValue)
		return errorCode;
	if(valueType != ValueTypeString)
		return ErrorTypeMismatch;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// position expression
	struct TypedValue posValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(posValue.type == ValueTypeError)
		return posValue.v.errorCode;

	size_t number = SIZE_MAX;
	if(interpreter->pc->type == TokenComma)
	{
		// comma
		++interpreter->pc;

		// number expression
		struct TypedValue numberValue = itp_evaluateExpression(core, TypeClassNumeric);
		if(numberValue.type == ValueTypeError)
			return numberValue.v.errorCode;
		number = numberValue.v.floatValue;
	}

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return ErrorSyntax;
	++interpreter->pc;

	// equal sign
	if(interpreter->pc->type != TokenEq)
		return ErrorSyntax;
	++interpreter->pc;

	// replace expression
	struct TypedValue replaceValue = itp_evaluateExpression(core, TypeClassString);
	if(replaceValue.type == ValueTypeError)
		return replaceValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		size_t index = posValue.v.floatValue - 1;
		size_t resultLen = strlen(varValue->stringValue->chars);

		struct RCString *resultRCString = varValue->stringValue;
		if(resultRCString->refCount > 1)
		{
			// copy string if shared
			resultRCString = rcstring_new(varValue->stringValue->chars, resultLen);
			rcstring_release(varValue->stringValue);
			varValue->stringValue = resultRCString;
		}

		if(index < resultLen)
		{
			char *resultString = resultRCString->chars;
			char *replaceString = replaceValue.v.stringValue->chars;
			size_t replaceLen = strlen(replaceString);
			if(number > replaceLen)
			{
				number = replaceLen;
			}
			if(index + number > resultLen)
			{
				number = resultLen - index;
			}

			for(size_t i = 0; i < number; i++)
			{
				resultString[index + i] = replaceString[i];
			}
			interpreter->cycles += number;
		}
		rcstring_release(replaceValue.v.stringValue);
	}

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


enum ErrorCode cmd_CALL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	if(interpreter->pass == PassRun && interpreter->thumbnail)
		return ErrorNotAllowedInThumbnail;

	// CALL
	struct Token *tokenCALL = interpreter->pc;
	++interpreter->pc;

	// Identifier
	if(interpreter->pc->type != TokenIdentifier)
		return ErrorExpectedSubprogramName;
	struct Token *tokenSubIdentifier = interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		struct SubItem *item = tok_getSub(&interpreter->tokenizer, tokenSubIdentifier->symbolIndex);
		if(!item)
			return ErrorUndefinedSubprogram;
		tokenCALL->jumpToken = item->token;
	}

	// optional arguments
	int numArguments = 0;
	if(interpreter->pc->type == TokenBracketOpen)
	{
		do
		{
			// bracket or comma
			++interpreter->pc;

			// argument
			struct Token *tokens = interpreter->pc;
			if((interpreter->pc->type == TokenIdentifier || interpreter->pc->type == TokenStringIdentifier) &&
			   tokens[1].type == TokenBracketOpen && tokens[2].type == TokenBracketClose)
			{
				// pass array by reference
				if(interpreter->pass == PassRun)
				{
					struct ArrayVariable *variable =
						var_getArrayVariable(interpreter, interpreter->pc->symbolIndex, interpreter->subLevel);
					if(!variable)
						return ErrorArrayNotDimensionized;

					enum ErrorCode errorCode = ErrorNone;
					var_createArrayVariable(
						interpreter, &errorCode, numArguments + 1, interpreter->subLevel + 1, variable);
					if(errorCode != ErrorNone)
						return errorCode;
				}
				interpreter->pc += 3;
			}
			else
			{
				// expression
				struct TypedValue value = itp_evaluateExpression(core, TypeClassAny);
				if(value.type == ValueTypeError)
					return value.v.errorCode;

				if(interpreter->pass == PassRun)
				{
					enum ErrorCode errorCode = ErrorNone;
					if(interpreter->lastVariableValue)
					{
						// pass by reference (simple variable or array element)
						enum ErrorCode errorCode = ErrorNone;
						var_createSimpleVariable(interpreter,
							&errorCode,
							numArguments + 1,
							interpreter->subLevel + 1,
							value.type,
							interpreter->lastVariableValue);
						if(errorCode != ErrorNone)
							return errorCode;
					}
					else
					{
						// pass by value
						struct SimpleVariable *variable = var_createSimpleVariable(
							interpreter, &errorCode, numArguments + 1, interpreter->subLevel + 1, value.type, NULL);
						if(!variable)
							return errorCode;

						variable->v = value.v;
					}
				}
			}
			++numArguments;
		} while(interpreter->pc->type == TokenComma);

		if(interpreter->pc->type != TokenBracketClose)
			return ErrorSyntax;
		++interpreter->pc;
	}

	if(interpreter->pass == PassRun)
	{
		enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeCALL, interpreter->pc);
		if(errorCode != ErrorNone)
			return errorCode;

		interpreter->pc = tokenCALL->jumpToken; // after sub name
		interpreter->subLevel++;

		// parameters
		if(interpreter->pc->type == TokenBracketOpen)
		{
			int parameterIndex = 0;
			do
			{
				if(parameterIndex >= numArguments)
					return ErrorArgumentCountMismatch;

				// bracket or comma
				++interpreter->pc;

				// parameter
				struct Token *tokenIdentifier = interpreter->pc;
				if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
					return ErrorSyntax;
				enum ValueType varType = itp_getIdentifierTokenValueType(tokenIdentifier);

				struct Token *nextToken = interpreter->pc + 1;
				if(nextToken->type == TokenBracketOpen)
				{
					// array
					struct ArrayVariable *variable =
						var_getArrayVariable(interpreter, parameterIndex + 1, interpreter->subLevel);
					if(!variable || variable->type != varType)
						return ErrorTypeMismatch;

					variable->symbolIndex = tokenIdentifier->symbolIndex;

					interpreter->pc += 2;

					if(interpreter->pc->type != TokenBracketClose)
						return ErrorSyntax;
					++interpreter->pc;
				}
				else
				{
					// simple variable
					struct SimpleVariable *variable =
						var_getSimpleVariable(interpreter, parameterIndex + 1, interpreter->subLevel);
					if(!variable || variable->type != varType)
						return ErrorTypeMismatch;

					variable->symbolIndex = tokenIdentifier->symbolIndex;

					++interpreter->pc;
				}

				++parameterIndex;
			} while(interpreter->pc->type == TokenComma);

			if(parameterIndex < numArguments)
				return ErrorArgumentCountMismatch;

			if(interpreter->pc->type != TokenBracketClose)
				return ErrorSyntax;
			++interpreter->pc;
		}
		else if(numArguments > 0)
		{
			return ErrorArgumentCountMismatch;
		}

		return ErrorNone;
	}
	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_SUB(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SUB
	struct Token *tokenSUB = interpreter->pc;
	++interpreter->pc;

	// Identifier
	if(interpreter->pc->type != TokenIdentifier)
		return ErrorExpectedSubprogramName;
	++interpreter->pc;

	// parameters
	if(interpreter->pc->type == TokenBracketOpen)
	{
		do
		{
			// bracket or comma
			++interpreter->pc;

			// parameter
			struct Token *tokenIdentifier = interpreter->pc;
			if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
				return ErrorSyntax;
			++interpreter->pc;

			if(interpreter->pc->type == TokenBracketOpen)
			{
				++interpreter->pc;
				if(interpreter->pc->type != TokenBracketClose)
					return ErrorSyntax;
				++interpreter->pc;
			}
		} while(interpreter->pc->type == TokenComma);

		if(interpreter->pc->type != TokenBracketClose)
			return ErrorSyntax;
		++interpreter->pc;
	}

	if(interpreter->pass == PassPrepare)
	{
		if(interpreter->numLabelStackItems > 0)
		{
			return ErrorSubCannotBeNested;
		}
		enum ErrorCode errorCode = lab_pushLabelStackItem(interpreter, LabelTypeSUB, tokenSUB);
		if(errorCode != ErrorNone)
			return errorCode;

		interpreter->subLevel++;

		// Eol
		if(interpreter->pc->type != TokenEol)
			return ErrorSyntax;
		++interpreter->pc;
	}
	else if(interpreter->pass == PassRun)
	{
		interpreter->pc = tokenSUB->jumpToken; // after END SUB
	}

	return ErrorNone;
}

enum ErrorCode cmd_END_SUB(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// END SUB
	++interpreter->pc;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		struct LabelStackItem *item = lab_popLabelStackItem(interpreter);
		if(!item)
		{
			return ErrorEndSubWithoutSub;
		}
		else if(item->type == LabelTypeSUB)
		{
			item->token->jumpToken = interpreter->pc;
		}
		else
		{
			enum ErrorCode errorCode = itp_labelStackError(item);
			return errorCode != ErrorNone ? errorCode : ErrorEndSubWithoutSub;
		}

		// Eol
		if(interpreter->pc->type != TokenEol)
			return ErrorSyntax;
		++interpreter->pc;
	}
	else if(interpreter->pass == PassRun)
	{
		struct LabelStackItem *itemCALL = lab_popLabelStackItem(interpreter);
		if(!itemCALL)
			return ErrorEndSubWithoutSub;

		// clean local variables
		var_freeSimpleVariables(interpreter, interpreter->subLevel);
		var_freeArrayVariables(interpreter, interpreter->subLevel);

		if(itemCALL->type == LabelTypeONCALL)
		{
			// exit from interrupt
			interpreter->exitEvaluation = true;
		}
		else if(itemCALL->type == LabelTypeCALL)
		{
			// jump back
			interpreter->pc = itemCALL->token; // after CALL
		}
		else
		{
			return ErrorEndSubWithoutSub;
		}
	}
	interpreter->subLevel--;

	return ErrorNone;
}

/*
   enum ErrorCode cmd_SHARED(struct Core *core)
   {
        struct Interpreter *interpreter = core->interpreter;
        if (interpreter->pass == PassPrepare && interpreter->subLevel == 0) return ErrorSharedOutsideOfASubprogram;

        do
        {
                // SHARED or comma
 ++interpreter->pc;

                // identifier
                struct Token *tokenIdentifier = interpreter->pc;
                if (tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier) return
   ErrorExpectedVariableIdentifier;
 ++interpreter->pc;

                enum ValueType varType = itp_getIdentifierTokenValueType(tokenIdentifier);
                int symbolIndex = tokenIdentifier->symbolIndex;

                if (interpreter->pc->type == TokenBracketOpen)
                {
                        // array
 ++interpreter->pc;

                        if (interpreter->pc->type != TokenBracketClose) return ErrorSyntax;
 ++interpreter->pc;

                        if (interpreter->pass == PassRun)
                        {
                                struct ArrayVariable *globalVariable = var_getArrayVariable(interpreter, symbolIndex, 0);
                                if (!globalVariable) return ErrorArrayNotDimensionized;

                                enum ErrorCode errorCode = ErrorNone;
                                var_createArrayVariable(interpreter, &errorCode, symbolIndex, interpreter->subLevel, globalVariable);
                                if (errorCode != ErrorNone) return errorCode;
                        }
                }
                else
                {
                        // simple variable
                        if (interpreter->pass == PassRun)
                        {
                                struct SimpleVariable *globalVariable = var_getSimpleVariable(interpreter, symbolIndex, 0);
                                if (!globalVariable) return ErrorVariableNotInitialized;

                                enum ErrorCode errorCode = ErrorNone;
                                var_createSimpleVariable(interpreter, &errorCode, symbolIndex, interpreter->subLevel, varType,
   &globalVariable->v); if (errorCode != ErrorNone) return errorCode;
                        }
                }
        }
        while (interpreter->pc->type == TokenComma);

        return itp_endOfCommand(interpreter);
   }
 */

enum ErrorCode cmd_GLOBAL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassPrepare && interpreter->subLevel > 0)
		return ErrorGlobalInsideOfASubprogram;

	do
	{
		// GLOBAL or comma
		++interpreter->pc;

		// identifier
		struct Token *tokenIdentifier = interpreter->pc;
		if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
			return ErrorSyntax;
		++interpreter->pc;

		int symbolIndex = tokenIdentifier->symbolIndex;

		if(interpreter->pass == PassRun)
		{
			struct SimpleVariable *variable = var_getSimpleVariable(interpreter, symbolIndex, 0);
			if(variable)
			{
				if(variable->subLevel != SUB_LEVEL_GLOBAL)
				{
					variable->subLevel = SUB_LEVEL_GLOBAL;
					var_invalidateLookupCaches(interpreter);
				}
			}
			else
			{
				enum ValueType varType = itp_getIdentifierTokenValueType(tokenIdentifier);
				enum ErrorCode errorCode = ErrorNone;
				variable =
					var_createSimpleVariable(interpreter, &errorCode, symbolIndex, SUB_LEVEL_GLOBAL, varType, NULL);
				if(!variable)
					return errorCode;
			}
		}
	} while(interpreter->pc->type == TokenComma);

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_EXIT_SUB(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// EXIT
	++interpreter->pc;

	// SUB
	if(interpreter->pc->type != TokenSUB)
		return ErrorSyntax;
	++interpreter->pc;

	if(interpreter->pass == PassPrepare)
	{
		if(interpreter->subLevel == 0)
			return ErrorExitSubOutsideOfASubprogram;
		return itp_endOfCommand(interpreter);
	}
	else if(interpreter->pass == PassRun)
	{
		struct LabelStackItem *itemCALL = lab_popLabelStackItem(interpreter);
		if(!itemCALL)
			return ErrorExitSubOutsideOfASubprogram;

		// clean local variables
		var_freeSimpleVariables(interpreter, interpreter->subLevel);
		var_freeArrayVariables(interpreter, interpreter->subLevel);

		if(itemCALL->type == LabelTypeONCALL)
		{
			// exit from interrupt
			interpreter->exitEvaluation = true;
		}
		else if(itemCALL->type == LabelTypeCALL)
		{
			// jump back
			interpreter->pc = itemCALL->token; // after CALL
		}
		else
		{
			return ErrorExitSubOutsideOfASubprogram;
		}
		interpreter->subLevel--;
	}
	return ErrorNone;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

enum ErrorCode cmd_PRINT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt && !interpreter->thumbnail)
		return ErrorNotAllowedInInterrupt;

	struct TextLib *lib = &interpreter->textLib;

	bool newLine = true;

	// PRINT
	++interpreter->pc;

	while(!itp_isEndOfCommand(interpreter))
	{
		struct TypedValue value = itp_evaluateExpression(core, TypeClassAny);
		if(value.type == ValueTypeError)
			return value.v.errorCode;

		if(interpreter->pass == PassRun)
		{
			if(value.type == ValueTypeString)
			{
				txtlib_printText(lib, value.v.stringValue->chars);
			}
			else if(value.type == ValueTypeFloat)
			{
				char buffer[20];
				snprintf(buffer, 20, "%0.10g", value.v.floatValue);
				txtlib_printText(lib, buffer);
			}
		}

		if(interpreter->pc->type == TokenComma)
		{
			if(interpreter->pass == PassRun)
			{
				txtlib_printText(lib, " ");
			}
			++interpreter->pc;
			newLine = false;
		}
		else if(interpreter->pc->type == TokenSemicolon)
		{
			++interpreter->pc;
			newLine = false;
		}
		else if(itp_isEndOfCommand(interpreter))
		{
			newLine = true;
		}
		else
		{
			return ErrorSyntax;
		}
	}

	if(interpreter->pass == PassRun && newLine)
	{
		txtlib_printText(lib, "\n");
	}
	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_INPUT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt)
		return ErrorNotAllowedInInterrupt;

	struct TextLib *lib = &interpreter->textLib;

	// INPUT
	++interpreter->pc;

	if(interpreter->pc->type == TokenString)
	{
		// prompt
		if(interpreter->pass == PassRun)
		{
			txtlib_printText(lib, interpreter->pc->stringValue->chars);
		}
		++interpreter->pc;

		// semicolon
		if(interpreter->pc->type != TokenSemicolon)
			return ErrorSyntax;
		++interpreter->pc;
	}

	if(interpreter->pass == PassRun)
	{
		txtlib_inputBegin(lib);
		interpreter->state = StateInput;
	}
	else
	{
		return cmd_endINPUT(core);
	}

	return ErrorNone;
}

enum ErrorCode cmd_endINPUT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// identifier
	enum ErrorCode errorCode = ErrorNone;
	enum ValueType valueType = ValueTypeNull;
	union Value *varValue = itp_readVariable(core, &valueType, &errorCode, true);
	if(!varValue)
		return errorCode;

	if(interpreter->pass == PassRun)
	{
		if(valueType == ValueTypeString)
		{
			struct RCString *rcstring =
				rcstring_new(interpreter->textLib.inputBuffer, interpreter->textLib.inputLength);
			if(!rcstring)
				return ErrorOutOfMemory;

			if(varValue->stringValue)
			{
				rcstring_release(varValue->stringValue);
			}
			varValue->stringValue = rcstring;
		}
		else if(valueType == ValueTypeFloat)
		{
			varValue->floatValue = atof(interpreter->textLib.inputBuffer);
		}
	}
	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_TEXT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// TEXT
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(yValue.type == ValueTypeError)
		return yValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// string value
	struct TypedValue stringValue = itp_evaluateExpression(core, TypeClassString);
	if(stringValue.type == ValueTypeError)
		return stringValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		struct TextLib *lib = &interpreter->textLib;
		txtlib_writeText(
			lib, stringValue.v.stringValue->chars, floorf(xValue.v.floatValue), floorf(yValue.v.floatValue));
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_NUMBER(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// NUMBER
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(xValue.type == ValueTypeError)
		return xValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(yValue.type == ValueTypeError)
		return yValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// number value
	struct TypedValue numberValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(numberValue.type == ValueTypeError)
		return numberValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// digits value
	struct TypedValue digitsValue = itp_evaluateExpression(core, TypeClassNumeric);
	if(digitsValue.type == ValueTypeError)
		return digitsValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		int digits = digitsValue.v.floatValue;
		struct TextLib *lib = &interpreter->textLib;
		txtlib_writeNumber(
			lib, numberValue.v.floatValue, digits, floorf(xValue.v.floatValue), floorf(yValue.v.floatValue));
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_CLS(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt && !interpreter->thumbnail)
		return ErrorNotAllowedInInterrupt;

	struct TextLib *lib = &interpreter->textLib;

	// CLS
	++interpreter->pc;

	if(itp_isEndOfCommand(interpreter))
	{
		if(interpreter->pass == PassRun)
		{
			// clear all
			txtlib_clearScreen(lib);
		}
	}
	else
	{
		// bg value
		struct TypedValue bgValue = itp_evaluateNumericExpression(core, 0, 3);
		if(bgValue.type == ValueTypeError)
			return bgValue.v.errorCode;

		if(interpreter->pass == PassRun)
		{
			// clear bg
			txtlib_clearBackground(lib, bgValue.v.floatValue);
		}
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_WINDOW(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt && !interpreter->thumbnail)
		return ErrorNotAllowedInInterrupt;

	// WINDOW
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateNumericExpression(core, 0, PLANE_COLUMNS - 1);
	if(xValue.type == ValueTypeError)
		return xValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateNumericExpression(core, 0, PLANE_ROWS - 1);
	if(yValue.type == ValueTypeError)
		return yValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// w value
	struct TypedValue wValue = itp_evaluateNumericExpression(core, 1, PLANE_COLUMNS);
	if(wValue.type == ValueTypeError)
		return wValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// h value
	struct TypedValue hValue = itp_evaluateNumericExpression(core, 1, PLANE_ROWS);
	if(hValue.type == ValueTypeError)
		return hValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// bg value
	struct TypedValue bgValue = itp_evaluateNumericExpression(core, 0, 3);
	if(bgValue.type == ValueTypeError)
		return bgValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		core->interpreter->textLib.windowX = xValue.v.floatValue;
		core->interpreter->textLib.windowY = yValue.v.floatValue;
		core->interpreter->textLib.windowWidth = wValue.v.floatValue;
		core->interpreter->textLib.windowHeight = hValue.v.floatValue;
		core->interpreter->textLib.bg = bgValue.v.floatValue;
		core->interpreter->textLib.cursorX = 0;
		core->interpreter->textLib.cursorY = 0;
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_WINDOW(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// WINDOW.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		switch(type)
		{
		case TokenWINDOWX:
			value.v.floatValue = interpreter->textLib.windowX;
			break;

		case TokenWINDOWY:
			value.v.floatValue = interpreter->textLib.windowY;
			break;

		case TokenWINDOWW:
			value.v.floatValue = interpreter->textLib.windowWidth;
			break;

		case TokenWINDOWH:
			value.v.floatValue = interpreter->textLib.windowHeight;
			break;

		default:
			assert(0);
			break;
		}
	}
	return value;
}

enum ErrorCode cmd_FONT(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// FONT
	++interpreter->pc;

	// char value
	struct TypedValue cValue = itp_evaluateNumericExpression(core, 0, NUM_CHARACTERS - 1);
	if(cValue.type == ValueTypeError)
		return cValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		interpreter->textLib.fontCharOffset = cValue.v.floatValue;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_LOCATE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt && !interpreter->thumbnail)
		return ErrorNotAllowedInInterrupt;

	// LOCATE
	++interpreter->pc;

	// x value
	struct TypedValue xValue = itp_evaluateNumericExpression(core, 0, 255);
	if(xValue.type == ValueTypeError)
		return xValue.v.errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y value
	struct TypedValue yValue = itp_evaluateNumericExpression(core, 0, 255);
	if(yValue.type == ValueTypeError)
		return yValue.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		core->interpreter->textLib.cursorX = xValue.v.floatValue;
		core->interpreter->textLib.cursorY = yValue.v.floatValue;
	}

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_CURSOR(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// CURSOR.?
	enum TokenType type = interpreter->pc->type;
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		switch(type)
		{
		case TokenCURSORX:
			value.v.floatValue = interpreter->textLib.cursorX;
			break;

		case TokenCURSORY:
			value.v.floatValue = interpreter->textLib.cursorY;
			break;

		default:
			assert(0);
			break;
		}
	}
	return value;
}

enum ErrorCode cmd_CLW(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt && !interpreter->thumbnail)
		return ErrorNotAllowedInInterrupt;

	// CLW
	++interpreter->pc;

	if(interpreter->pass == PassRun)
	{
		txtlib_clearWindow(&interpreter->textLib);
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_TRACE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	struct TextLib *lib = &core->overlay->textLib;
	bool debug = interpreter->debug;

	do
	{
		// TRACE or comma
		bool separate = (interpreter->pc->type == TokenComma);
		++interpreter->pc;

		struct TypedValue value = itp_evaluateExpression(core, TypeClassAny);
		if(value.type == ValueTypeError)
			return value.v.errorCode;

		if(interpreter->pass == PassRun)
		{
			if(separate && debug)
			{
				txtlib_printText(lib, " ");
			}
			if(value.type == ValueTypeString)
			{
				if(debug)
				{
					txtlib_printText(lib, value.v.stringValue->chars);
				}
				rcstring_release(value.v.stringValue);
			}
			else if(value.type == ValueTypeFloat)
			{
				if(debug)
				{
					char buffer[20];
					snprintf(buffer, 20, "%0.10g", value.v.floatValue);
					txtlib_printText(lib, buffer);
				}
			}
		}
	} while(interpreter->pc->type == TokenComma);

	if(interpreter->pass == PassRun && debug)
	{
		txtlib_printText(lib, "\n");
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_MESSAGE(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// MESSAGE
	++interpreter->pc;

	struct TypedValue value = itp_evaluateExpression(core, TypeClassAny);
	if(value.type == ValueTypeError)
		return value.v.errorCode;

	if(interpreter->pass == PassRun)
	{
		if(value.type == ValueTypeString)
		{
			overlay_message(core, value.v.stringValue->chars);
			rcstring_release(value.v.stringValue);
		}
		else
			return ErrorTypeMismatch;
	}

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


enum ErrorCode cmd_LET(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// identifier
	enum ErrorCode errorCode = ErrorNone;
	enum ValueType valueType = ValueTypeNull;
	union Value *varValue = itp_readVariable(core, &valueType, &errorCode, true);
	if(!varValue)
		return errorCode;
	if(interpreter->pc->type != TokenEq)
		return ErrorSyntax;
	++interpreter->pc;

	// value
	struct TypedValue value = itp_evaluateExpression(core, TypeClassAny);
	if(value.type == ValueTypeError)
		return value.v.errorCode;
	if(value.type != valueType)
		return ErrorTypeMismatch;

	if(interpreter->pass == PassRun)
	{
		if(valueType == ValueTypeString && varValue->stringValue)
		{
			rcstring_release(varValue->stringValue);
		}
		*varValue = value.v;
	}

	return itp_endOfCommand(interpreter);
}

enum ErrorCode cmd_DIM(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pass == PassRun && interpreter->mode == ModeInterrupt && !interpreter->thumbnail)
		return ErrorNotAllowedInInterrupt;

	bool isGlobal = false;
	struct Token *nextToken = interpreter->pc + 1;
	if(nextToken->type == TokenGLOBAL)
	{
		++interpreter->pc;
		if(interpreter->pass == PassPrepare && interpreter->subLevel > 0)
			return ErrorGlobalInsideOfASubprogram;
		isGlobal = true;
	}

	do
	{
		// DIM, GLOBAL or comma
		++interpreter->pc;

		// identifier
		struct Token *tokenIdentifier = interpreter->pc;
		++interpreter->pc;
		if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
		{
			return ErrorSyntax;
		}

		int numDimensions = 0;
		int dimensionSizes[MAX_ARRAY_DIMENSIONS];

		if(interpreter->pc->type != TokenBracketOpen)
			return ErrorSyntax;
		++interpreter->pc;

		for(int i = 0; i < MAX_ARRAY_DIMENSIONS; i++)
		{
			struct TypedValue value = itp_evaluateExpression(core, TypeClassNumeric);
			if(value.type == ValueTypeError)
				return value.v.errorCode;

			dimensionSizes[i] = value.v.floatValue + 1; // value is max index, so size is +1
			numDimensions++;

			if(interpreter->pc->type == TokenComma)
			{
				++interpreter->pc;
			}
			else
			{
				break;
			}
		}

		if(interpreter->pc->type != TokenBracketClose)
			return ErrorSyntax;
		++interpreter->pc;

		if(interpreter->pass == PassRun)
		{
			enum ErrorCode errorCode = ErrorNone;
			struct ArrayVariable *variable =
				var_dimVariable(interpreter, &errorCode, tokenIdentifier->symbolIndex, numDimensions, dimensionSizes);
			if(!variable)
				return errorCode;
			variable->type = (tokenIdentifier->type == TokenStringIdentifier) ? ValueTypeString : ValueTypeFloat;
			if(isGlobal)
			{
				variable->subLevel = SUB_LEVEL_GLOBAL;
				var_invalidateLookupCaches(interpreter);
			}
			interpreter->cycles += variable->numValues;
		}
	} while(interpreter->pc->type == TokenComma);

	return itp_endOfCommand(interpreter);
}

struct TypedValue fnc_UBOUND(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// UBOUND
	++interpreter->pc;

	// bracket open
	if(interpreter->pc->type != TokenBracketOpen)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	// array
	if(interpreter->pc->type != TokenIdentifier && interpreter->pc->type != TokenStringIdentifier)
		return val_makeError(ErrorSyntax);
	int symbolIndex = interpreter->pc->symbolIndex;
	++interpreter->pc;

	int d = 0;
	if(interpreter->pc->type == TokenComma)
	{
		// comma
		++interpreter->pc;

		// dimension value
		struct TypedValue dValue = itp_evaluateNumericExpression(core, 1, MAX_ARRAY_DIMENSIONS);
		if(dValue.type == ValueTypeError)
			return val_makeError(dValue.v.errorCode);

		d = dValue.v.floatValue - 1;
	}

	// bracket close
	if(interpreter->pc->type != TokenBracketClose)
		return val_makeError(ErrorSyntax);
	++interpreter->pc;

	struct TypedValue value;
	value.type = ValueTypeFloat;

	if(interpreter->pass == PassRun)
	{
		struct ArrayVariable *variable = var_getArrayVariable(interpreter, symbolIndex, interpreter->subLevel);
		if(!variable)
			return val_makeError(ErrorArrayNotDimensionized);

		value.v.floatValue = variable->dimensionSizes[d] - 1;
	}
	return value;
}

enum ErrorCode cmd_SWAP(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// SWAP
	++interpreter->pc;

	enum ErrorCode errorCode = ErrorNone;

	// x identifier
	enum ValueType xValueType = ValueTypeNull;
	union Value *xVarValue = itp_readVariable(core, &xValueType, &errorCode, false);
	if(!xVarValue)
		return errorCode;

	// comma
	if(interpreter->pc->type != TokenComma)
		return ErrorSyntax;
	++interpreter->pc;

	// y identifier
	enum ValueType yValueType = ValueTypeNull;
	union Value *yVarValue = itp_readVariable(core, &yValueType, &errorCode, false);
	if(!yVarValue)
		return errorCode;

	if(xValueType != yValueType)
		return ErrorTypeMismatch;

	if(interpreter->pass == PassRun)
	{
		union Value spareValue = *xVarValue;
		*xVarValue = *yVarValue;
		*yVarValue = spareValue;
	}

	return itp_endOfCommand(interpreter);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


void dat_nextData(struct Interpreter *interpreter)
{
	if(!interpreter->currentDataValueToken)
		return; // out of data

	interpreter->currentDataValueToken++;
	if(interpreter->currentDataValueToken->type == TokenComma)
	{
		// value follows
		interpreter->currentDataValueToken++;
	}
	else
	{
		// next DATA line
		interpreter->currentDataToken = interpreter->currentDataToken->jumpToken;
		if(interpreter->currentDataToken)
		{
			interpreter->currentDataValueToken = interpreter->currentDataToken + 1; // after DATA
		}
		else
		{
			interpreter->currentDataValueToken = NULL;
		}
	}
}

void dat_restoreData(struct Interpreter *interpreter, struct Token *jumpToken)
{
	if(jumpToken)
	{
		struct Token *dataToken = interpreter->firstData;
		while(dataToken && dataToken < jumpToken)
		{
			dataToken = dataToken->jumpToken;
		}
		interpreter->currentDataToken = dataToken;
	}
	else
	{
		interpreter->currentDataToken = interpreter->firstData;
	}

	if(interpreter->currentDataToken)
	{
		interpreter->currentDataValueToken = interpreter->currentDataToken + 1; // after DATA
	}
	else
	{
		interpreter->currentDataValueToken = NULL;
	}
}

struct Token *dat_reachData(struct Interpreter *interpreter, struct Token *jumpToken)
{
	struct Token *dataToken = NULL;
	if(jumpToken)
	{
		dataToken = interpreter->firstData;
		while(dataToken && dataToken < jumpToken)
		{
			dataToken = dataToken->jumpToken;
		}
	}
	return dataToken;
}

struct Token *dat_readData(struct Token *dataToken, int skip)
{
	while(dataToken)
	{
		switch(dataToken->type)
		{
		case TokenDATA:
			dataToken += 1;
			break;

		case TokenApostrophe:
			dataToken += 1;
			break;

		case TokenComma:
			dataToken += 1;
			break;

		case TokenEol:
			dataToken += 1;
			break;

		case TokenFloat:
		case TokenMinus:
		case TokenString:
			if(skip-- > 0)
				dataToken += dataToken->type == TokenMinus ? 2 : 1;
			else
				return dataToken;
			break;

		default:
			return NULL;
		}
	}
	return NULL;
}

float dat_readFloat(struct Token *jumpToken, int skip, float def)
{
	struct Token *dataToken = dat_readData(jumpToken, skip);
	if(!dataToken)
		return def;
	if(dataToken->type == TokenMinus)
		return -(dataToken + 1)->floatValue;
	if(dataToken->type == TokenFloat)
		return dataToken->floatValue;
	else
		return def;
}

uint8_t dat_readU8(struct Token *jumpToken, int skip, uint8_t def)
{
	struct Token *dataToken = dat_readData(jumpToken, skip);
	if(!dataToken)
		return def;
	if(dataToken->type == TokenMinus)
		return -(uint8_t)((dataToken + 1)->floatValue);
	if(dataToken->type == TokenFloat)
		return (uint8_t)dataToken->floatValue;
	else
		return def;
}

struct RCString *dat_readString(struct Token *jumpToken, int skip)
{
	struct Token *dataToken = dat_readData(jumpToken, skip);
	if(!dataToken)
		return NULL;
	if(dataToken->type == TokenString)
		return dataToken->stringValue;
	else
		return NULL;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


const char *ErrorStrings[] = {"OK",

			      "Could Not Open Program",
			      "Too Many Tokens",
			      "ROM Is Full",
			      "Index Already Defined",
			      "Unterminated String",
			      "Unexpected Character",
			      "Reserved Keyword",
			      "Syntax Error",
			      "Symbol Name Too Long",
			      "Too Many Symbols",
			      "Type Mismatch",
			      "Out Of Memory",
			      "ELSE Without IF",
			      "END IF Without IF",
			      "Expected Command",
			      "NEXT Without FOR",
			      "LOOP Without DO",
			      "UNTIL Without REPEAT",
			      "WEND Without WHILE",
			      "Label Already Defined",
			      "Too Many Labels",
			      "ErrorExpectedLabel",
			      "Undefined Label",
			      "Array Not Dimensionized",
			      "Array Already Dimensionized",
			      "Variable Already Used",
			      "Index Out Of Bounds",
			      "Wrong Number Of Dimensions",
			      "Invalid Parameter",
			      "RETURN Without GOSUB",
			      "Stack Overflow",
			      "Out Of Data",
			      "Illegal Memory Access",
			      "Too Many CPU Cycles In Interrupt",
			      "Not Allowed In Interrupt",
			      "IF Without END IF",
			      "FOR Without NEXT",
			      "DO Without LOOP",
			      "REPEAT Without UNTIL",
			      "WHILE Without WEND",
			      "EXIT Not Inside Loop",
			      "Directory Not Loaded",
			      "Division By Zero",
			      "Variable Not Initialized",
			      "Array Variable Without Index",
			      "END SUB Without SUB",
			      "SUB Without END SUB",
			      "SUB Cannot Be Nested",
			      "Undefined Subprogram",
			      "Expected Subprogram Name",
			      "Argument Count Mismatch",
			      "SUB Already Defined",
			      "Too Many Subprograms",
			      "SHARED Outside Of A Subprogram",
			      "GLOBAL Inside Of A Subprogram",
			      "EXIT SUB Outside Of A Subprogram",
			      "Automatic Pause Not Disabled",
			      "Not Allowed Outside Of Interrupt",
			      "Not enough storage space on the device",
			      "Random using address not seeded",
			      "Assertion Failed",
			      "Not Allowed In Thumbnail",

			      "Out of error"};

const char *err_getString(enum ErrorCode errorCode)
{
	return ErrorStrings[errorCode];
}

struct CoreError err_makeCoreError(enum ErrorCode code, int sourcePosition, int symbolIndex)
{
	struct CoreError error = {code, sourcePosition, symbolIndex};
	return error;
}

struct CoreError err_noCoreError(void)
{
	struct CoreError error = {ErrorNone, 0};
	return error;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct TypedValue itp_evaluateExpressionLevel(struct Core *core, int level);
struct TypedValue itp_evaluatePrimaryExpression(struct Core *core);
struct TypedValue itp_evaluateFunction(struct Core *core);

void itp_init(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	interpreter->romDataManager.data = core->machine->cartridgeRom;

	// global null string
	interpreter->nullString = rcstring_new(NULL, 0);
	if(!interpreter->nullString)
		exit(EXIT_FAILURE);
}

void itp_deinit(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	itp_freeProgram(core);

	// Free null string
	if(interpreter->nullString)
	{
		rcstring_release(interpreter->nullString);
		interpreter->nullString = NULL;
	}
}

struct CoreError itp_compileProgram(struct Core *core, const char *sourceCode)
{
	struct Interpreter *interpreter = core->interpreter;

	itp_freeProgram(core);

	// Parse source code

	size_t len = strlen(sourceCode);
	char *buffer = malloc(len + 1);
	if(buffer)
		memcpy(buffer, sourceCode, len + 1);
	else
		return err_makeCoreError(ErrorOutOfMemory, -1, -1);
	interpreter->sourceCode = buffer;

	struct CoreError error = tok_tokenizeUppercaseProgram(&interpreter->tokenizer, interpreter->sourceCode);
	if(error.code != ErrorNone)
	{
		return error;
	}

	struct DataManager *romDataManager = &interpreter->romDataManager;
	error = data_uppercaseImport(romDataManager, interpreter->sourceCode, false);
	if(error.code != ErrorNone)
		return error;

	// add default characters if ROM entry 0 is unused
	struct DataEntry *entry0 = &romDataManager->entries[0];
	if(entry0->length == 0 && (DATA_SIZE - data_currentSize(romDataManager)) >= 1024)
	{
		data_setEntry(romDataManager, 0, "FONT", (uint8_t *)DefaultCharacters, 1024);
	}

	// Prepare commands

	interpreter->pc = interpreter->tokenizer.tokens;
	interpreter->pass = PassPrepare;
	interpreter->exitEvaluation = false;
	interpreter->subLevel = 0;
	interpreter->numLabelStackItems = 0;
	interpreter->isSingleLineIf = false;
	interpreter->compat = false;
	interpreter->lockPortrait = false;

	enum ErrorCode errorCode;
	do
	{
		errorCode = itp_evaluateCommand(core);
	} while(errorCode == ErrorNone && interpreter->pc->type != TokenUndefined);

	if(errorCode != ErrorNone)
		return err_makeCoreError(errorCode, interpreter->pc->sourcePosition, -1);

	if(interpreter->numLabelStackItems > 0)
	{
		struct LabelStackItem *item = &interpreter->labelStackItems[interpreter->numLabelStackItems - 1];
		errorCode = itp_labelStackError(item);
		if(errorCode != ErrorNone)
		{
			return err_makeCoreError(errorCode, item->token->sourcePosition, -1);
		}
	}

	// prepare for run

	interpreter->pc = interpreter->tokenizer.tokens;
	interpreter->cycles = 0;
	interpreter->interruptOverCycles = 0;
	interpreter->waitTap = false;
	interpreter->pass = PassRun;
	interpreter->state = StateEvaluate;
	interpreter->mode = ModeNone;
	interpreter->pauseAtWait = false;
	interpreter->thumbnail = false;
	interpreter->thumbnailPending = false;
	interpreter->logGoto = false;
	interpreter->logGosub = false;
	interpreter->currentDataToken = interpreter->firstData;
	interpreter->currentDataValueToken = interpreter->firstData ? interpreter->firstData + 1 : NULL;
	interpreter->isSingleLineIf = false;
	interpreter->lastFrameIOStatus.value = 0;
	interpreter->tapPending = false;
	interpreter->tapRead = false;
	interpreter->seed = 0;
	interpreter->numAssertions = 0;
	interpreter->simulatedKeyboardOn = false;

	// variable lookup inline cache (see itp_readVariable); epoch 0 means "no token can match"
	interpreter->varShadowEpoch = 1;
	for(int i = 0; i < interpreter->tokenizer.numTokens; i++)
	{
		interpreter->tokenizer.tokens[i].varCacheSlot = -1;
		interpreter->tokenizer.tokens[i].varCacheEpoch = 0;
	}

	memset(&interpreter->textLib, 0, sizeof(struct TextLib));
	memset(&interpreter->spritesLib, 0, sizeof(struct SpritesLib));
	memset(&interpreter->audioLib, 0, sizeof(struct AudioLib));
	memset(&interpreter->particlesLib, 0, sizeof(struct ParticlesLib));
	interpreter->textLib.core = core;
	interpreter->spritesLib.core = core;
	interpreter->audioLib.core = core;
	interpreter->particlesLib.core = core;

	return err_noCoreError();
}

void itp_runProgram(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	switch(interpreter->state)
	{
	case StateEvaluate: {
		if(interpreter->waitTap)
		{
			if(core->machine->ioRegisters.status.touch && !interpreter->lastFrameIOStatus.touch)
			{
				interpreter->waitTap = false;
				interpreter->tapRead = true;
			}
			else
			{
				interpreter->waitCount = 1;
			}
		}

		if(interpreter->waitCount > 0)
		{
			--interpreter->waitCount;
			break;
		}

		interpreter->mode = ModeMain;
		interpreter->exitEvaluation = false;
		enum ErrorCode errorCode = ErrorNone;

		while(errorCode == ErrorNone && interpreter->cycles < MAX_CYCLES_TOTAL_PER_FRAME &&
		      interpreter->state == StateEvaluate && !interpreter->exitEvaluation)
		{
			errorCode = itp_evaluateCommand(core);
		}

		if(interpreter->cycles >= MAX_CYCLES_TOTAL_PER_FRAME)
		{
			machine_suspendEnergySaving(core, 2);
		}

		interpreter->mode = ModeNone;
		if(errorCode != ErrorNone)
		{
			int symbolIndex = -1;
			if(interpreter->pc->sourcePosition > 0)
				symbolIndex = (interpreter->pc - 1)->symbolIndex;
			struct CoreError err = err_makeCoreError(errorCode, interpreter->pc->sourcePosition, symbolIndex);
			itp_endProgram(core);
			delegate_interpreterDidFail(core, err);
		}
		break;
	}

	case StateInput: {
		if(txtlib_inputUpdate(&interpreter->textLib))
		{
			interpreter->state = StateEvaluate;
			cmd_endINPUT(core);
		}
		break;
	}

	case StateNoProgram:
	case StatePaused:
	case StateEnd:
	case StateWaitForDisk:
		break;
	}
}

void itp_runInterrupt(struct Core *core, enum InterruptType type)
{
	struct Interpreter *interpreter = core->interpreter;

	// thumbnail mode is terminal: no other interrupt may run program code any more
	if(interpreter->thumbnail && type != InterruptTypeThumbnail)
		return;

	switch(interpreter->state)
	{
	case StateEvaluate:
	case StateInput:
	case StatePaused:
	case StateWaitForDisk: {
		struct Token *startToken = NULL;

		int mainCycles = interpreter->cycles;
		interpreter->cycles = 0;

		switch(type)
		{
		case InterruptTypeRaster:
			startToken = interpreter->currentOnRasterToken;
			interpreter->maxCycles = MAX_CYCLES_PER_RASTER;
			break;

		case InterruptTypeVBL:
			startToken = interpreter->currentOnVBLToken;
			interpreter->maxCycles = MAX_CYCLES_PER_VBL;
			// update audio player
			audlib_update(&interpreter->audioLib);
			break;

		case InterruptTypeParticle:
			startToken = interpreter->currentOnParticleToken;
			interpreter->maxCycles = MAX_CYCLES_PER_PARTICLE;
			break;

		case InterruptTypeEmitter:
			startToken = interpreter->currentOnEmitterToken;
			interpreter->maxCycles = MAX_CYCLES_PER_EMITTER;
			break;

		case InterruptTypeThumbnail:
			startToken = interpreter->currentOnThumbnailToken;
			interpreter->maxCycles = MAX_CYCLES_PER_THUMBNAIL;
			break;
		}

		if(startToken)
		{
			interpreter->mode = ModeInterrupt;
			interpreter->exitEvaluation = false;
			struct Token *pc = interpreter->pc;
			interpreter->pc = startToken;
			interpreter->subLevel++;

			enum ErrorCode errorCode = ErrorNone;

			if(type == InterruptTypeParticle)
			{
				if(interpreter->pc->type == TokenBracketOpen)
				{
					// SUB gnagna (
					++interpreter->pc;

					// SUB gnagna ( sprite_id
					struct Token *tokenIdentifier = interpreter->pc;
					if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
						errorCode = ErrorSyntax;
					enum ValueType varType = itp_getIdentifierTokenValueType(tokenIdentifier);
					if(varType == ValueTypeFloat)
					{
						// pass by value
						struct SimpleVariable *variable =
							var_createSimpleVariable(interpreter, &errorCode, 1, 1, varType, NULL);
						if(variable)
						{
							if(interpreter->pass == PassRun)
								variable->v.floatValue = (float)interpreter->particlesLib.interrupt_sprite_id;
							variable->symbolIndex = tokenIdentifier->symbolIndex;
						}
						++interpreter->pc;
					}
					else
						errorCode = ErrorTypeMismatch;

					// SUB gnagna ( sprite_id, )
					if(interpreter->pc->type != TokenComma)
						errorCode = ErrorArgumentCountMismatch;
					++interpreter->pc;

					// SUB gnagna ( sprite_id, particle_addr
					tokenIdentifier = interpreter->pc;
					if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
						errorCode = ErrorSyntax;
					varType = itp_getIdentifierTokenValueType(tokenIdentifier);
					if(varType == ValueTypeFloat)
					{
						// pass by value
						struct SimpleVariable *variable =
							var_createSimpleVariable(interpreter, &errorCode, 1, 1, varType, NULL);
						if(variable)
						{
							if(interpreter->pass == PassRun)
								variable->v.floatValue = (float)interpreter->particlesLib.interrupt_particle_addr;
							variable->symbolIndex = tokenIdentifier->symbolIndex;
						}
						++interpreter->pc;
					}
					else
						errorCode = ErrorTypeMismatch;

					// SUB gnagna ( sprite_id, particle_addr )
					if(interpreter->pc->type != TokenBracketClose)
						errorCode = ErrorSyntax;
					++interpreter->pc;
				}
				else
					errorCode = ErrorArgumentCountMismatch;
			}

			else if(type == InterruptTypeEmitter)
			{
				if(interpreter->pc->type == TokenBracketOpen)
				{
					// SUB gnagna (
					++interpreter->pc;

					// SUB gnagna ( emitter_id
					struct Token *tokenIdentifier = interpreter->pc;
					if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
						errorCode = ErrorSyntax;
					enum ValueType varType = itp_getIdentifierTokenValueType(tokenIdentifier);
					if(varType == ValueTypeFloat)
					{
						// pass by value
						struct SimpleVariable *variable =
							var_createSimpleVariable(interpreter, &errorCode, 1, 1, varType, NULL);
						if(variable)
						{
							if(interpreter->pass == PassRun)
								variable->v.floatValue = (float)interpreter->particlesLib.interrupt_emitter_id;
							variable->symbolIndex = tokenIdentifier->symbolIndex;
						}
						++interpreter->pc;
					}
					else
						errorCode = ErrorTypeMismatch;

					// SUB gnagna ( emitter_id, )
					if(interpreter->pc->type != TokenComma)
						errorCode = ErrorArgumentCountMismatch;
					++interpreter->pc;

					// SUB gnagna ( emitter_id, emitter_addr
					tokenIdentifier = interpreter->pc;
					if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
						errorCode = ErrorSyntax;
					varType = itp_getIdentifierTokenValueType(tokenIdentifier);
					if(varType == ValueTypeFloat)
					{
						// pass by value
						struct SimpleVariable *variable =
							var_createSimpleVariable(interpreter, &errorCode, 1, 1, varType, NULL);
						if(variable)
						{
							if(interpreter->pass == PassRun)
								variable->v.floatValue = (float)interpreter->particlesLib.interrupt_emitter_addr;
							variable->symbolIndex = tokenIdentifier->symbolIndex;
						}
						++interpreter->pc;
					}
					else
						errorCode = ErrorTypeMismatch;

					// SUB gnagna ( emitter_id, emitter_addr )
					if(interpreter->pc->type != TokenBracketClose)
						errorCode = ErrorSyntax;
					++interpreter->pc;
				}
				else
					errorCode = ErrorArgumentCountMismatch;
			}

			if(errorCode != ErrorNone)
			{
				itp_endProgram(core);
				delegate_interpreterDidFail(core, err_makeCoreError(errorCode, interpreter->pc->sourcePosition, -1));
			}

			errorCode = lab_pushLabelStackItem(interpreter, LabelTypeONCALL, startToken);

			while(errorCode == ErrorNone
			      // cycles can exceed interrupt limit (see interruptOverCycles), but there is still a hard limit for
			      // extreme cases
			      && interpreter->cycles < MAX_CYCLES_TOTAL_PER_FRAME && !interpreter->exitEvaluation)
			{
				errorCode = itp_evaluateCommand(core);
			}

			interpreter->mode = ModeNone;

			if(interpreter->cycles >= MAX_CYCLES_TOTAL_PER_FRAME)
			{
				itp_endProgram(core);
				delegate_interpreterDidFail(
					core, err_makeCoreError(ErrorTooManyCPUCyclesInInterrupt, interpreter->pc->sourcePosition, -1));
			}
			else if(errorCode != ErrorNone)
			{
				itp_endProgram(core);
				delegate_interpreterDidFail(core, err_makeCoreError(errorCode, interpreter->pc->sourcePosition, -1));
			}
			else
			{
				interpreter->pc = pc;
			}
		}

		// calculate cycles exceeding limit
		interpreter->interruptOverCycles += interpreter->cycles - interpreter->maxCycles;
		if(interpreter->interruptOverCycles < 0)
		{
			interpreter->interruptOverCycles = 0;
		}

		// sum of interrupt's and main cycle count
		interpreter->cycles += mainCycles;
		interpreter->maxCycles = MAX_CYCLES_TOTAL_PER_FRAME;

		break;
	}

	case StateNoProgram:
	case StateEnd:
		break;
	}
}

bool itp_readTap(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	bool touchDidBegin = core->machine->ioRegisters.status.touch && !interpreter->lastFrameIOStatus.touch;
	bool tap = touchDidBegin || interpreter->tapPending;
	if(tap)
	{
		interpreter->tapRead = true;
	}
	return tap;
}

void itp_didFinishVBL(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	union IOStatus status = core->machine->ioRegisters.status;
	bool touchDidBegin = status.touch && !interpreter->lastFrameIOStatus.touch;
	interpreter->tapPending = (touchDidBegin || interpreter->tapPending) && !interpreter->tapRead;
	interpreter->tapRead = false;
	interpreter->lastFrameIOStatus = status;

	// timer
	interpreter->timer++;
	if(interpreter->timer >= TIMER_WRAP_VALUE)
	{
		interpreter->timer = 0;
	}

	// // pause
	// if (core->machine->ioRegisters.status.pause)
	// {
	// 	if (interpreter->state == StateEvaluate)
	// 	{
	// 		interpreter->state = StatePaused;
	// 		overlay_updateState(core);
	// 		core->machine->ioRegisters.status.pause = 0;
	// 	}
	// 	else if (interpreter->state == StatePaused)
	// 	{
	// 		interpreter->state = StateEvaluate;
	// 		overlay_updateState(core);
	// 		core->machine->ioRegisters.status.pause = 0;
	// 	}
	// }

	// CPU load (rounded up)
	int currentCpuLoad = (interpreter->cycles * 100 + MAX_CYCLES_TOTAL_PER_FRAME - 1) / MAX_CYCLES_TOTAL_PER_FRAME;
	if(currentCpuLoad > interpreter->cpuLoadMax)
	{
		interpreter->cpuLoadMax = currentCpuLoad;
	}
	++interpreter->cpuLoadTimer;
	if(interpreter->cpuLoadTimer >= 30)
	{
		interpreter->cpuLoadTimer = 0;
		interpreter->cpuLoadDisplay = interpreter->cpuLoadMax;
		interpreter->cpuLoadMax = currentCpuLoad;
	}

	// reset CPU cycles
	interpreter->cycles = interpreter->cycles - MAX_CYCLES_TOTAL_PER_FRAME;
	if(interpreter->cycles < 0)
	{
		interpreter->cycles = 0;
	}
}

void itp_endProgram(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	interpreter->state = StateEnd;
	interpreter->interruptOverCycles = 0;
}

void itp_freeProgram(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	interpreter->state = StateNoProgram;
	interpreter->firstData = NULL;
	interpreter->lastData = NULL;
	interpreter->currentDataToken = NULL;
	interpreter->currentDataValueToken = NULL;
	interpreter->currentOnRasterToken = NULL;
	interpreter->currentOnVBLToken = NULL;
	interpreter->currentOnThumbnailToken = NULL;
	interpreter->lastVariableValue = NULL;

	var_freeSimpleVariables(interpreter, SUB_LEVEL_GLOBAL);
	var_freeArrayVariables(interpreter, SUB_LEVEL_GLOBAL);
	tok_freeTokens(&interpreter->tokenizer);

	if(interpreter->sourceCode)
	{
		free((void *)interpreter->sourceCode);
		interpreter->sourceCode = NULL;
	}
}

enum ValueType itp_getIdentifierTokenValueType(struct Token *token)
{
	if(token->type == TokenIdentifier)
	{
		return ValueTypeFloat;
	}
	else if(token->type == TokenStringIdentifier)
	{
		return ValueTypeString;
	}
	return ValueTypeNull;
}

// Cache the variable slot
static struct SimpleVariable *itp_lookupSimpleVariable(struct Interpreter *interpreter, struct Token *tokenIdentifier, int symbolIndex)
{
	int cached = tokenIdentifier->varCacheSlot;
	// varShadowEpoch guarantees the hit is also the *newest* legal match. Only a newly created variable can shadow an older one
	if(cached >= 0 && !(cached & VAR_CACHE_ARRAY_BIT) && tokenIdentifier->varCacheEpoch == interpreter->varShadowEpoch && cached < interpreter->numSimpleVariables)
	{
		struct SimpleVariable *variable = &interpreter->simpleVariables[cached];
		if(variable->symbolIndex == symbolIndex && (variable->subLevel == interpreter->subLevel || variable->subLevel == SUB_LEVEL_GLOBAL))
		{
			return variable;
		}
	}

	struct SimpleVariable *variable = var_getSimpleVariable(interpreter, symbolIndex, interpreter->subLevel);
	if(variable)
	{
		tokenIdentifier->varCacheSlot = (int16_t)(variable - interpreter->simpleVariables);
		tokenIdentifier->varCacheEpoch = interpreter->varShadowEpoch;
	}
	return variable;
}

static struct ArrayVariable *itp_lookupArrayVariable( struct Interpreter *interpreter, struct Token *tokenIdentifier, int symbolIndex)
{
	int cached = tokenIdentifier->varCacheSlot;
	if(cached >= 0 && (cached & VAR_CACHE_ARRAY_BIT) && tokenIdentifier->varCacheEpoch == interpreter->varShadowEpoch)
	{
		int slot = cached & ~VAR_CACHE_ARRAY_BIT;
		if(slot < interpreter->numArrayVariables)
		{
			struct ArrayVariable *variable = &interpreter->arrayVariables[slot];
			if(variable->symbolIndex == symbolIndex && (variable->subLevel == interpreter->subLevel || variable->subLevel == SUB_LEVEL_GLOBAL))
			{
				return variable;
			}
		}
	}

	struct ArrayVariable *variable = var_getArrayVariable(interpreter, symbolIndex, interpreter->subLevel);
	if(variable)
	{
		tokenIdentifier->varCacheSlot = (int16_t)((variable - interpreter->arrayVariables) | VAR_CACHE_ARRAY_BIT);
		tokenIdentifier->varCacheEpoch = interpreter->varShadowEpoch;
	}
	return variable;
}

union Value *itp_readVariable(struct Core *core, enum ValueType *type, enum ErrorCode *errorCode, bool forWriting)
{
	struct Interpreter *interpreter = core->interpreter;

	struct Token *tokenIdentifier = interpreter->pc;

	if(tokenIdentifier->type != TokenIdentifier && tokenIdentifier->type != TokenStringIdentifier)
	{
		*errorCode = ErrorSyntax;
		return NULL;
	}

	enum ValueType varType = itp_getIdentifierTokenValueType(tokenIdentifier);
	if(type)
	{
		*type = varType;
	}

	int symbolIndex = tokenIdentifier->symbolIndex;
	++interpreter->pc;
	++interpreter->cycles;

	if(interpreter->pc->type == TokenBracketOpen)
	{
		// array
		++interpreter->pc;

		struct ArrayVariable *variable = NULL;
		if(interpreter->pass == PassRun)
		{
			variable = itp_lookupArrayVariable(interpreter, tokenIdentifier, symbolIndex);
			if(!variable)
			{
				*errorCode = ErrorArrayNotDimensionized;
				return NULL;
			}
		}

		int indices[MAX_ARRAY_DIMENSIONS];
		int numDimensions = 0;

		for(int i = 0; i < MAX_ARRAY_DIMENSIONS; i++)
		{
			struct TypedValue indexValue = itp_evaluateExpression(core, TypeClassNumeric);
			if(indexValue.type == ValueTypeError)
			{
				*errorCode = indexValue.v.errorCode;
				return NULL;
			}

			numDimensions++;

			if(interpreter->pass == PassRun)
			{
				if(numDimensions <= variable->numDimensions &&
				   (indexValue.v.floatValue < 0 || indexValue.v.floatValue >= variable->dimensionSizes[i]))
				{
					*errorCode = ErrorIndexOutOfBounds;
					return NULL;
				}

				indices[i] = indexValue.v.floatValue;
			}

			if(interpreter->pc->type == TokenComma)
			{
				++interpreter->pc;
			}
			else
			{
				break;
			}
		}

		if(interpreter->pc->type != TokenBracketClose)
		{
			*errorCode = ErrorSyntax;
			return NULL;
		}
		++interpreter->pc;

		if(interpreter->pass == PassRun)
		{
			if(numDimensions != variable->numDimensions)
			{
				*errorCode = ErrorWrongNumberOfDimensions;
				return NULL;
			}
			return var_getArrayValue(interpreter, variable, indices);
		}
	}
	else
	{
		// simple variable
		if(interpreter->pass == PassRun)
		{
			struct SimpleVariable *variable = itp_lookupSimpleVariable(interpreter, tokenIdentifier, symbolIndex);
			if(!variable)
			{
				// check if variable name is already used for array
				if(var_getArrayVariable(interpreter, symbolIndex, interpreter->subLevel))
				{
					*errorCode = ErrorArrayVariableWithoutIndex;
					return NULL;
				}
				if(!forWriting)
				{
					*errorCode = ErrorVariableNotInitialized;
					return NULL;
				}
				variable =
					var_createSimpleVariable(interpreter, errorCode, symbolIndex, interpreter->subLevel, varType, NULL);
				if(!variable)
					return NULL;

				// creating also update the epoch, so cache it under the new one
				tokenIdentifier->varCacheSlot = (int16_t)(variable - interpreter->simpleVariables);
				tokenIdentifier->varCacheEpoch = interpreter->varShadowEpoch;
			}
			if(variable->isReference)
			{
				return variable->v.reference;
			}
			return &variable->v;
		}
	}
	return &ValueDummy;
}

enum ErrorCode itp_checkTypeClass(struct Interpreter *interpreter, enum ValueType valueType, enum TypeClass typeClass)
{
	if(interpreter->pass == PassPrepare && valueType != ValueTypeError)
	{
		if(typeClass == TypeClassString && valueType != ValueTypeString)
		{
			return ErrorTypeMismatch;
		}
		else if(typeClass == TypeClassNumeric && valueType != ValueTypeFloat)
		{
			return ErrorTypeMismatch;
		}
	}
	return ErrorNone;
}

struct TypedValue itp_evaluateExpression(struct Core *core, enum TypeClass typeClass)
{
	struct TypedValue value = itp_evaluateExpressionLevel(core, 0);
	if(value.type != ValueTypeError)
	{
		enum ErrorCode errorCode = itp_checkTypeClass(core->interpreter, value.type, typeClass);
		if(errorCode != ErrorNone)
		{
			value.type = ValueTypeError;
			value.v.errorCode = errorCode;
		}
	}
	return value;
}

struct TypedValue itp_evaluateNumericExpression(struct Core *core, int min, int max)
{
	struct TypedValue value = itp_evaluateExpressionLevel(core, 0);
	if(value.type != ValueTypeError)
	{
		enum ErrorCode errorCode = ErrorNone;
		if(core->interpreter->pass == PassPrepare)
		{
			if(value.type != ValueTypeFloat)
			{
				errorCode = ErrorTypeMismatch;
			}
		}
		else if(core->interpreter->pass == PassRun)
		{
			if((int)value.v.floatValue < min || (int)value.v.floatValue > max)
			{
				errorCode = ErrorInvalidParameter;
			}
		}
		if(errorCode != ErrorNone)
		{
			value.type = ValueTypeError;
			value.v.errorCode = errorCode;
		}
	}
	return value;
}

struct TypedValue itp_evaluateOptionalExpression(struct Core *core, enum TypeClass typeClass)
{
	if(core->interpreter->pc->type == TokenComma || core->interpreter->pc->type == TokenBracketClose ||
	   itp_isEndOfCommand(core->interpreter))
	{
		struct TypedValue value;
		value.type = ValueTypeNull;
		return value;
	}
	return itp_evaluateExpression(core, typeClass);
}

struct TypedValue itp_evaluateOptionalNumericExpression(struct Core *core, int min, int max)
{
	if(core->interpreter->pc->type == TokenComma || core->interpreter->pc->type == TokenBracketClose ||
	   itp_isEndOfCommand(core->interpreter))
	{
		struct TypedValue value;
		value.type = ValueTypeNull;
		return value;
	}
	return itp_evaluateNumericExpression(core, min, max);
}

bool itp_isTokenLevel(enum TokenType token, int level)
{
	switch(level)
	{
	case 0:
		return token == TokenXOR || token == TokenOR;
	case 1:
		return token == TokenAND;
	//        case 2:
	//            return token == TokenNOT;
	case 3:
		return token == TokenEq || token == TokenUneq || token == TokenGr || token == TokenLe || token == TokenGrEq ||
		       token == TokenLeEq;
	case 4:
		return token == TokenPlus || token == TokenMinus;
	case 5:
		return token == TokenMOD;
	case 6:
		return token == TokenMul || token == TokenDiv || token == TokenDivInt;
	//        case 7:
	//            return token == TokenPlus || token == TokenMinus; // unary
	case 8:
		return token == TokenPow;
	}
	return false;
}

struct TypedValue itp_evaluateExpressionLevel(struct Core *core, int level)
{
	struct Interpreter *interpreter = core->interpreter;
	enum TokenType type = interpreter->pc->type;

	if(level == 2 && type == TokenNOT)
	{
		++interpreter->pc;
		++interpreter->cycles;
		struct TypedValue value = itp_evaluateExpressionLevel(core, level + 1);
		if(value.type == ValueTypeError)
			return value;
		enum ErrorCode errorCode = itp_checkTypeClass(core->interpreter, value.type, TypeClassNumeric);
		if(errorCode != ErrorNone)
		{
			value.type = ValueTypeError;
			value.v.errorCode = errorCode;
		}
		else
		{
			value.v.floatValue = ~((int)value.v.floatValue);
		}
		interpreter->lastVariableValue = NULL;
		return value;
	}
	if(level == 7 && (type == TokenPlus || type == TokenMinus)) // unary
	{
		++interpreter->pc;
		++interpreter->cycles;
		struct TypedValue value = itp_evaluateExpressionLevel(core, level + 1);
		if(value.type == ValueTypeError)
			return value;
		enum ErrorCode errorCode = itp_checkTypeClass(core->interpreter, value.type, TypeClassNumeric);
		if(errorCode != ErrorNone)
		{
			value.type = ValueTypeError;
			value.v.errorCode = errorCode;
		}
		else if(type == TokenMinus)
		{
			value.v.floatValue = -value.v.floatValue;
		}
		interpreter->lastVariableValue = NULL;
		return value;
	}
	if(level == 9)
	{
		return itp_evaluatePrimaryExpression(core);
	}

	struct TypedValue value = itp_evaluateExpressionLevel(core, level + 1);
	if(value.type == ValueTypeError)
		return value;

	while(itp_isTokenLevel(interpreter->pc->type, level))
	{
		enum TokenType type = interpreter->pc->type;
		++interpreter->pc;
		++interpreter->cycles;
		struct TypedValue rightValue = itp_evaluateExpressionLevel(core, level + 1);
		if(rightValue.type == ValueTypeError)
			return rightValue;

		struct TypedValue newValue;
		if(value.type != rightValue.type)
		{
			newValue.type = ValueTypeError;
			newValue.v.errorCode = ErrorTypeMismatch;
			return newValue;
		}

		if(value.type == ValueTypeFloat)
		{
			newValue.type = ValueTypeFloat;
			switch(type)
			{
			case TokenXOR: {
				int leftInt = value.v.floatValue;
				int rightInt = rightValue.v.floatValue;
				newValue.v.floatValue = (leftInt ^ rightInt);
				break;
			}
			case TokenOR: {
				int leftInt = value.v.floatValue;
				int rightInt = rightValue.v.floatValue;
				newValue.v.floatValue = (leftInt | rightInt);
				break;
			}
			case TokenAND: {
				int leftInt = value.v.floatValue;
				int rightInt = rightValue.v.floatValue;
				newValue.v.floatValue = (leftInt & rightInt);
				break;
			}
			case TokenEq: {
				if(is_equal_approx(value.v.floatValue, rightValue.v.floatValue))
					newValue.v.floatValue = BAS_TRUE;
				else
					newValue.v.floatValue = BAS_FALSE;
				break;
			}
			case TokenUneq: {
				if(is_equal_approx(value.v.floatValue, rightValue.v.floatValue))
					newValue.v.floatValue = BAS_FALSE;
				else
					newValue.v.floatValue = BAS_TRUE;
				break;
			}
			case TokenGr: {
				newValue.v.floatValue = (value.v.floatValue > rightValue.v.floatValue) ? BAS_TRUE : BAS_FALSE;
				break;
			}
			case TokenLe: {
				newValue.v.floatValue = (value.v.floatValue < rightValue.v.floatValue) ? BAS_TRUE : BAS_FALSE;
				break;
			}
			case TokenGrEq: {
				newValue.v.floatValue = (value.v.floatValue >= rightValue.v.floatValue) ? BAS_TRUE : BAS_FALSE;
				break;
			}
			case TokenLeEq: {
				newValue.v.floatValue = (value.v.floatValue <= rightValue.v.floatValue) ? BAS_TRUE : BAS_FALSE;
				break;
			}
			case TokenPlus: {
				newValue.v.floatValue = value.v.floatValue + rightValue.v.floatValue;
				break;
			}
			case TokenMinus: {
				newValue.v.floatValue = value.v.floatValue - rightValue.v.floatValue;
				break;
			}
			case TokenMOD: {
				if(interpreter->pass == PassRun)
				{
					int rightInt = (int)rightValue.v.floatValue;
					if(rightInt == 0)
					{
						newValue.type = ValueTypeError;
						newValue.v.errorCode = ErrorDivisionByZero;
					}
					else
					{
						newValue.v.floatValue = (int)value.v.floatValue % rightInt;
					}
				}
				break;
			}
			case TokenMul: {
				newValue.v.floatValue = value.v.floatValue * rightValue.v.floatValue;
				break;
			}
			case TokenDiv: {
				if(interpreter->pass == PassRun)
				{
					if(rightValue.v.floatValue == 0.0f)
					{
						newValue.type = ValueTypeError;
						newValue.v.errorCode = ErrorDivisionByZero;
					}
					else
					{
						newValue.v.floatValue = value.v.floatValue / rightValue.v.floatValue;
					}
				}
				break;
			}
			case TokenDivInt: {
				if(interpreter->pass == PassRun)
				{
					int rightInt = (int)rightValue.v.floatValue;
					if(rightInt == 0)
					{
						newValue.type = ValueTypeError;
						newValue.v.errorCode = ErrorDivisionByZero;
					}
					else
					{
						newValue.v.floatValue = (int)value.v.floatValue / rightInt;
					}
				}
				break;
			}
			case TokenPow: {
				newValue.v.floatValue = powf(value.v.floatValue, rightValue.v.floatValue);
				break;
			}
			default: {
				newValue.type = ValueTypeError;
				newValue.v.errorCode = ErrorSyntax;
			}
			}
		}
		else if(value.type == ValueTypeString)
		{
			switch(type)
			{
			case TokenEq: {
				newValue.type = ValueTypeFloat;
				if(interpreter->pass == PassRun)
				{
					newValue.v.floatValue =
						(strcmp(value.v.stringValue->chars, rightValue.v.stringValue->chars) == 0) ? BAS_TRUE : BAS_FALSE;
				}
				break;
			}
			case TokenUneq: {
				newValue.type = ValueTypeFloat;
				if(interpreter->pass == PassRun)
				{
					newValue.v.floatValue =
						(strcmp(value.v.stringValue->chars, rightValue.v.stringValue->chars) != 0) ? BAS_TRUE : BAS_FALSE;
				}
				break;
			}
			case TokenGr: {
				newValue.type = ValueTypeFloat;
				if(interpreter->pass == PassRun)
				{
					newValue.v.floatValue =
						(strcmp(value.v.stringValue->chars, rightValue.v.stringValue->chars) > 0) ? BAS_TRUE : BAS_FALSE;
				}
				break;
			}
			case TokenLe: {
				newValue.type = ValueTypeFloat;
				if(interpreter->pass == PassRun)
				{
					newValue.v.floatValue =
						(strcmp(value.v.stringValue->chars, rightValue.v.stringValue->chars) < 0) ? BAS_TRUE : BAS_FALSE;
				}
				break;
			}
			case TokenGrEq: {
				newValue.type = ValueTypeFloat;
				if(interpreter->pass == PassRun)
				{
					newValue.v.floatValue =
						(strcmp(value.v.stringValue->chars, rightValue.v.stringValue->chars) >= 0) ? BAS_TRUE : BAS_FALSE;
				}
				break;
			}
			case TokenLeEq: {
				newValue.type = ValueTypeFloat;
				if(interpreter->pass == PassRun)
				{
					newValue.v.floatValue =
						(strcmp(value.v.stringValue->chars, rightValue.v.stringValue->chars) <= 0) ? BAS_TRUE : BAS_FALSE;
				}
				break;
			}
			case TokenPlus: {
				newValue.type = ValueTypeString;
				if(interpreter->pass == PassRun)
				{
					size_t len1 = strlen(value.v.stringValue->chars);
					size_t len2 = strlen(rightValue.v.stringValue->chars);
					newValue.v.stringValue = rcstring_new(NULL, len1 + len2);
					strcpy(newValue.v.stringValue->chars, value.v.stringValue->chars);
					strcpy(&newValue.v.stringValue->chars[len1], rightValue.v.stringValue->chars);
					interpreter->cycles += len1 + len2;
				}
				break;
			}
			case TokenXOR:
			case TokenOR:
			case TokenAND:
			case TokenMinus:
			case TokenMOD:
			case TokenMul:
			case TokenDiv:
			case TokenDivInt:
			case TokenPow: {
				newValue.type = ValueTypeError;
				newValue.v.errorCode = ErrorTypeMismatch;
				break;
			}
			default: {
				newValue.type = ValueTypeError;
				newValue.v.errorCode = ErrorSyntax;
			}
			}
			if(interpreter->pass == PassRun)
			{
				rcstring_release(value.v.stringValue);
				rcstring_release(rightValue.v.stringValue);
			}
		}
		else
		{
			assert(0);
			newValue.v.floatValue = 0;
		}

		value = newValue;
		interpreter->lastVariableValue = NULL;
		if(value.type == ValueTypeError)
			break;
	}
	return value;
}

struct TypedValue itp_evaluatePrimaryExpression(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;

	// check for function
	struct TypedValue value = itp_evaluateFunction(core);
	if(value.type != ValueTypeNull)
	{
		++interpreter->cycles;
		interpreter->lastVariableValue = NULL;
		return value;
	}

	interpreter->lastVariableValue = NULL;

	// native types
	switch(interpreter->pc->type)
	{
	case TokenFloat: {
		value.type = ValueTypeFloat;
		value.v.floatValue = interpreter->pc->floatValue;
		++interpreter->pc;
		++interpreter->cycles;
		break;
	}
	case TokenString: {
		value.type = ValueTypeString;
		value.v.stringValue = interpreter->pc->stringValue;
		if(interpreter->pass == PassRun)
		{
			rcstring_retain(interpreter->pc->stringValue);
		}
		++interpreter->pc;
		++interpreter->cycles;
		break;
	}
	case TokenIdentifier:
	case TokenStringIdentifier: {
		enum ErrorCode errorCode = ErrorNone;
		enum ValueType valueType = ValueTypeNull;

		// is a label name
		struct JumpLabelItem *item = tok_getJumpLabel(&interpreter->tokenizer, interpreter->pc->symbolIndex);
		if(item)
		{
			struct RCString *str = dat_readString(item->token, 0);
			if(str)
			{
				value.type = ValueTypeString;
				value.v.stringValue = str;
				if(interpreter->pass == PassRun)
					rcstring_retain(value.v.stringValue);
			}
			else
			{
				value.type = ValueTypeFloat;
				value.v.floatValue = dat_readFloat(item->token, 0, 0.0);
			}
			++interpreter->pc;
			++interpreter->cycles;
			break;
		}

		// is a variable name
		union Value *varValue = itp_readVariable(core, &valueType, &errorCode, false);
		if(varValue)
		{
			value.type = valueType;
			value.v = *varValue;
			interpreter->lastVariableValue = varValue;
			if(interpreter->pass == PassRun && valueType == ValueTypeString)
			{
				rcstring_retain(varValue->stringValue);
			}
			break;
		}

		value.type = ValueTypeError;
		value.v.errorCode = errorCode;
		break;
	}
	case TokenBracketOpen: {
		++interpreter->pc;
		value = itp_evaluateExpression(core, TypeClassAny);
		if(value.type == ValueTypeError)
			return value;
		if(interpreter->pc->type != TokenBracketClose)
		{
			value.type = ValueTypeError;
			value.v.errorCode = ErrorSyntax;
		}
		else
		{
			++interpreter->pc;
			interpreter->lastVariableValue = NULL;
		}
		break;
	}
	default: {
		value.type = ValueTypeError;
		value.v.errorCode = ErrorSyntax;
	}
	}
	return value;
}

bool itp_isEndOfCommand(struct Interpreter *interpreter)
{
	enum TokenType type = interpreter->pc->type;
	return (type == TokenEol || type == TokenELSE);
}

enum ErrorCode itp_endOfCommand(struct Interpreter *interpreter)
{
	enum TokenType type = interpreter->pc->type;
	if(type == TokenEol)
	{
		interpreter->isSingleLineIf = false;
		++interpreter->pc;
		return ErrorNone;
	}
	return (type == TokenELSE) ? ErrorNone : ErrorSyntax;
}

enum TokenType itp_getNextTokenType(struct Interpreter *interpreter)
{
	return (interpreter->pc + 1)->type;
}

struct TypedValue itp_evaluateFunction(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	switch(interpreter->pc->type)
	{
	case TokenASC:
		return fnc_ASC(core);

	case TokenBIN:
	case TokenHEX:
		return fnc_BIN_HEX(core);

	case TokenCHR:
		return fnc_CHR(core);

	case TokenINSTR:
		return fnc_INSTR(core);

	case TokenLEFTStr:
	case TokenRIGHTStr:
		return fnc_LEFTStr_RIGHTStr(core);

	case TokenLEN:
		return fnc_LEN(core);

	case TokenMID:
		return fnc_MID(core);

	case TokenSTR:
		return fnc_STR(core);

	case TokenVAL:
		return fnc_VAL(core);

	case TokenPEEK:
	case TokenPEEKW:
	case TokenPEEKL:
		return fnc_PEEK(core);

	case TokenPI:
		return fnc_math0(core);

	case TokenABS:
	case TokenCOS:
	case TokenEXP:

	case TokenINT:
	case TokenLOG:
	case TokenSGN:
	case TokenSIN:
	case TokenSQR:
	case TokenTAN:
		return fnc_math1(core);

	case TokenATAN:
	case TokenMAX:
	case TokenMIN:
		return fnc_math2(core);

	case TokenCLAMP:
	case TokenLERP:
		return fnc_math3(core);

	case TokenRND:
		return fnc_RND(core);

	case TokenINKEY:
		return fnc_INKEY(core);

	case TokenUBOUND:
		return fnc_UBOUND(core);

	case TokenROM:
	case TokenSIZE:
		return fnc_ROM_SIZE(core);

	case TokenCOLOR:
		return fnc_COLOR(core);

	case TokenTIMER:
	case TokenRASTER:
		// case TokenDISPLAY:
		return fnc_screen0(core);

	case TokenSCROLLX:
	case TokenSCROLLY:
		return fnc_SCROLL_X_Y(core);

	case TokenCELLA:
	case TokenCELLC:
		return fnc_CELL(core);

	case TokenMCELLA:
	case TokenMCELLC:
		return fnc_MCELL(core);

	case TokenCURSORX:
	case TokenCURSORY:
		return fnc_CURSOR(core);

	case TokenWINDOWX:
	case TokenWINDOWY:
	case TokenWINDOWW:
	case TokenWINDOWH:
		return fnc_WINDOW(core);

	// case TokenUP:
	// case TokenDOWN:
	// case TokenLEFT:
	// case TokenRIGHT:
	//     return fnc_UP_DOWN_LEFT_RIGHT(core);

	// case TokenBUTTON:
	//     return fnc_BUTTON(core);

	case TokenSPRITEX:
	case TokenSPRITEY:
	case TokenSPRITEC:
	case TokenSPRITEA:
		return fnc_SPRITE(core);

	case TokenSPRITE:
		return fnc_SPRITE_HIT(core);

	case TokenHIT:
		return fnc_HIT(core);

	case TokenTOUCH:
		return fnc_TOUCH(core);

	case TokenTAP:
		return fnc_TAP(core);

	case TokenTOUCHX:
	case TokenTOUCHY:
		return fnc_TOUCH_X_Y(core);

	case TokenTOUCHPX:
	case TokenTOUCHPY:
		return fnc_TOUCH_PX_PY(core);

	case TokenTOUCHTAP:
	case TokenTOUCHDRAG:
	case TokenTOUCHLONG:
	case TokenTOUCHCHANGE:
		return fnc_TOUCH_TAP_DRAG_LONG_CHANGE(core);

	case TokenSHOWNW:
	case TokenSHOWNH:
		return fnc_SHOWN(core);

	case TokenSAFEL:
	case TokenSAFET:
	case TokenSAFER:
	case TokenSAFEB:
		return fnc_SAFE(core);

	case TokenFILE:
		return fnc_FILE(core);

	case TokenFSIZE:
		return fnc_FSIZE(core);

	case TokenMUSIC:
		return fnc_MUSIC(core);

	case TokenEASE:
		return fnc_EASE(core);

	case TokenCEIL:
		return fnc_math1(core);

	case TokenFLOOR:
		return fnc_math1(core);

	case TokenKEYBOARD:
		return fnc_KEYBOARD(core);

	default:
		break;
	}
	struct TypedValue value;
	value.type = ValueTypeNull;
	return value;
}

enum ErrorCode itp_evaluateCommand(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	enum TokenType type = interpreter->pc->type;
	if(type != TokenApostrophe && type != TokenEol && type != TokenUndefined)
	{
		++interpreter->cycles;
	}
	switch(type)
	{
	case TokenUndefined:
		if(interpreter->pass == PassRun)
		{
			itp_endProgram(core);
		}
		break;

	case TokenApostrophe:
		++interpreter->pc;
		break;

	case TokenLabel:
		++interpreter->pc;
		if(interpreter->pc->type != TokenEol)
			return ErrorSyntax;
		++interpreter->pc;
		break;

	case TokenEol:
		interpreter->isSingleLineIf = false;
		++interpreter->pc;
		break;

	case TokenASSERT:
		return cmd_ASSERT(core);

	case TokenEND:
		switch(itp_getNextTokenType(interpreter))
		{
		case TokenIF:
			return cmd_END_IF(core);

		case TokenSUB:
			return cmd_END_SUB(core);

		default:
			return cmd_END(core);
		}
		break;

	case TokenIdentifier:
	case TokenStringIdentifier:
		return cmd_LET(core);

	case TokenDIM:
		return cmd_DIM(core);

	case TokenPRINT:
		return cmd_PRINT(core);

	case TokenCLS:
		return cmd_CLS(core);

	case TokenINPUT:
		return cmd_INPUT(core);

	case TokenIF:
		return cmd_IF(core, false);

	case TokenELSE:
		return cmd_ELSE(core);

	case TokenFOR:
		return cmd_FOR(core);

	case TokenNEXT:
		return cmd_NEXT(core);

	case TokenGOTO:
		return cmd_GOTO(core);

	case TokenGOSUB:
		return cmd_GOSUB(core);

	case TokenRETURN:
		return cmd_RETURN(core);

	case TokenDATA:
		return cmd_DATA(core);

	case TokenREAD:
		return cmd_READ(core);

	case TokenSKIP:
		return cmd_SKIP(core);

	case TokenRESTORE:
		return cmd_RESTORE(core);

	case TokenPOKE:
	case TokenPOKEW:
	case TokenPOKEL:
		return cmd_POKE(core);

	case TokenFILL:
		return cmd_FILL(core);

	case TokenCOPY:
		return cmd_COPY(core);

	case TokenROL:
	case TokenROR:
		return cmd_ROL_ROR(core);

	case TokenWAIT:
		return cmd_WAIT(core);

	case TokenON:
		return cmd_ON(core);

	case TokenSWAP:
		return cmd_SWAP(core);

	case TokenTEXT:
		return cmd_TEXT(core);

	case TokenNUMBER:
		return cmd_NUMBER(core);

	case TokenDO:
		return cmd_DO(core);

	case TokenLOOP:
		return cmd_LOOP(core);

	case TokenREPEAT:
		return cmd_REPEAT(core);

	case TokenUNTIL:
		return cmd_UNTIL(core);

	case TokenWHILE:
		return cmd_WHILE(core);

	case TokenWEND:
		return cmd_WEND(core);

	case TokenSYSTEM:
		return cmd_SYSTEM(core);

	case TokenCOMPAT:
		return cmd_COMPAT(core);

	case TokenRANDOMIZE:
		return cmd_RANDOMIZE(core);

	case TokenADD:
		return cmd_ADD(core);

	case TokenINC:
	case TokenDEC:
		return cmd_INC_DEC(core);

	case TokenLEFTStr:
	case TokenRIGHTStr:
		return cmd_LEFT_RIGHT(core);

	case TokenMID:
		return cmd_MID(core);

	case TokenWINDOW:
		return cmd_WINDOW(core);

	case TokenFONT:
		return cmd_FONT(core);

	case TokenLOCATE:
		return cmd_LOCATE(core);

	case TokenCLW:
		return cmd_CLW(core);

	case TokenBG:
		switch(itp_getNextTokenType(interpreter))
		{
		case TokenSOURCE:
			return cmd_BG_SOURCE(core);

		case TokenCOPY:
			return cmd_BG_COPY(core);

		case TokenSCROLL:
			return cmd_BG_SCROLL(core);

		case TokenFILL:
			return cmd_BG_FILL(core);

		case TokenTINT:
			return cmd_BG_TINT(core);

		case TokenVIEW:
			return cmd_BG_VIEW(core);

		default:
			return cmd_BG(core);
		}
		break;

	case TokenATTR:
		return cmd_ATTR(core);

	case TokenPAL:
		return cmd_PAL(core);

	case TokenFLIP:
		return cmd_FLIP(core);

	case TokenPRIO:
		return cmd_PRIO(core);

	case TokenCELL:
		return cmd_CELL(core);
		break;

	case TokenTINT:
		return cmd_TINT(core);

	case TokenMCELL:
		return cmd_MCELL(core);

	case TokenPALETTE:
		return cmd_PALETTE(core);

	case TokenSCROLL:
		return cmd_SCROLL(core);

	// case TokenDISPLAY:
	//     return cmd_DISPLAY(core);

	case TokenSPRITEA:
		return cmd_SPRITE_A(core);

	case TokenSPRITE:
		switch(itp_getNextTokenType(interpreter))
		{
		case TokenOFF:
			return cmd_SPRITE_OFF(core);

		case TokenVIEW:
			return cmd_SPRITE_VIEW(core);

		default:
			return cmd_SPRITE(core);
		}
		break;

	case TokenSAVE:
		return cmd_SAVE(core);

	case TokenLOAD:
		return cmd_LOAD(core);

	case TokenFILES:
		return cmd_FILES(core);

	// case TokenGAMEPAD:
	//     return cmd_GAMEPAD(core);

	case TokenKEYBOARD:
		return cmd_KEYBOARD(core);

	// case TokenTOUCHSCREEN:
	//     return cmd_TOUCHSCREEN(core);

	case TokenTRACE:
		return cmd_TRACE(core);

	case TokenCALL:
		return cmd_CALL(core);

	case TokenSUB:
		return cmd_SUB(core);

	case TokenGLOBAL:
		return cmd_GLOBAL(core);

	case TokenEXIT:
		switch(itp_getNextTokenType(interpreter))
		{
		case TokenSUB:
			return cmd_EXIT_SUB(core);
		default:
			return cmd_EXIT(core);
		}
		break;

	case TokenPAUSE:
		return cmd_PAUSE(core);

	case TokenSOUND:
		switch(itp_getNextTokenType(interpreter))
		{
		//                case TokenCOPY:
		//                    return cmd_SOUND_COPY(core);

		case TokenSOURCE:
			return cmd_SOUND_SOURCE(core);

		default:
			return cmd_SOUND(core);
		}
		break;

	case TokenVOLUME:
		return cmd_VOLUME(core);

	case TokenENVELOPE:
		return cmd_ENVELOPE(core);

	case TokenLFO:
		switch(itp_getNextTokenType(interpreter))
		{
		case TokenWAVE:
			return cmd_LFO_WAVE(core);

		default:
			return cmd_LFO(core);
		}
		break;

	case TokenLFOA:
		return cmd_LFO_A(core);

	case TokenPLAY:
		return cmd_PLAY(core);

	case TokenSTOP:
		return cmd_STOP(core);

	case TokenMUSIC:
		return cmd_MUSIC(core);

	case TokenTRACK:
		return cmd_TRACK(core);

	case TokenPARTICLE:
		return cmd_PARTICLE(core);

	case TokenEMITTER:
		return cmd_EMITTER(core);

	case TokenMESSAGE:
		return cmd_MESSAGE(core);

	case TokenDMA:
		return cmd_DMA_COPY(core);

	case TokenHAPTIC:
		return cmd_HAPTIC(core);

	default:
		printf("Command not implemented: %s\n", TokenStrings[interpreter->pc->type]);
		return ErrorSyntax;
	}
	return ErrorNone;
}

enum ErrorCode itp_labelStackError(struct LabelStackItem *item)
{
	switch(item->type)
	{
	case LabelTypeIF:
	case LabelTypeELSEIF:
	case LabelTypeELSE:
		return ErrorIfWithoutEndIf;

	case LabelTypeFOR:
		return ErrorForWithoutNext;

	case LabelTypeDO:
		return ErrorDoWithoutLoop;

	case LabelTypeREPEAT:
		return ErrorRepeatWithoutUntil;

	case LabelTypeWHILE:
		return ErrorWhileWithoutWend;

	case LabelTypeSUB:
		return ErrorSubWithoutEndSub;

	case LabelTypeFORVar:
	case LabelTypeFORLimit:
	case LabelTypeGOSUB:
	case LabelTypeCALL:
	case LabelTypeONCALL:
	default: // FIXME: Do I need this?
		// should not happen in compile time
		return ErrorSyntax;
	}
}

bool is_zero_approx(float x)
{
	return fabsf(x) < FLT_EPSILON * 2;
}

bool is_equal_approx(float x, float y)
{
	return fabsf(x - y) < FLT_EPSILON * 2;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

enum ErrorCode itp_evaluateSimpleAttributes(struct Core *core, struct SimpleAttributes *attrs)
{
	struct Interpreter *interpreter = core->interpreter;

	attrs->pal = -1;
	attrs->flipX = -1;
	attrs->flipY = -1;
	attrs->prio = -1;
	attrs->size = -1;

	bool changed = false;
	bool checked = false;

	do
	{
		checked = false;

		// PAL
		if(interpreter->pc->type == TokenPAL && attrs->pal == -1)
		{
			++interpreter->pc;

			struct TypedValue value = itp_evaluateNumericExpression(core, 0, NUM_PALETTES - 1);
			if(value.type == ValueTypeError)
				return value.v.errorCode;
			attrs->pal = value.v.floatValue;

			checked = true;
		}

		// FLIP
		if(interpreter->pc->type == TokenFLIP && attrs->flipX == -1)
		{
			++interpreter->pc;

			struct TypedValue fxValue = itp_evaluateNumericExpression(core, -1, 1);
			if(fxValue.type == ValueTypeError)
				return fxValue.v.errorCode;
			attrs->flipX = fxValue.v.floatValue ? 1 : 0;

			// comma
			if(interpreter->pc->type != TokenComma)
				return ErrorSyntax;
			++interpreter->pc;

			struct TypedValue fyValue = itp_evaluateNumericExpression(core, -1, 1);
			if(fyValue.type == ValueTypeError)
				return fyValue.v.errorCode;
			attrs->flipY = fyValue.v.floatValue ? 1 : 0;

			checked = true;
		}

		// PRIO
		if(interpreter->pc->type == TokenPRIO && attrs->prio == -1)
		{
			++interpreter->pc;

			struct TypedValue value = itp_evaluateNumericExpression(core, -1, 1);
			if(value.type == ValueTypeError)
				return value.v.errorCode;
			attrs->prio = value.v.floatValue ? 1 : 0;

			checked = true;
		}

		// SIZE
		if(interpreter->pc->type == TokenSIZE && attrs->size == -1)
		{
			++interpreter->pc;

			struct TypedValue value = itp_evaluateNumericExpression(core, 0, 3);
			if(value.type == ValueTypeError)
				return value.v.errorCode;
			attrs->size = value.v.floatValue;

			checked = true;
		}

		changed |= checked;
	} while(checked);

	if(!changed)
		return ErrorSyntax;

	return ErrorNone;
}

struct TypedValue itp_evaluateCharAttributes(struct Core *core, union CharacterAttributes oldAttr)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pc->type == TokenBracketOpen)
	{
		// bracket open
		interpreter->pc++;

		// obsolete syntax!

		union CharacterAttributes resultAttr = oldAttr;

		struct TypedValue palValue = {ValueTypeNull, 0};
		struct TypedValue fxValue = {ValueTypeNull, 0};
		struct TypedValue fyValue = {ValueTypeNull, 0};
		struct TypedValue priValue = {ValueTypeNull, 0};
		struct TypedValue sValue = {ValueTypeNull, 0};

		// palette value
		palValue = itp_evaluateOptionalNumericExpression(core, 0, NUM_PALETTES - 1);
		if(palValue.type == ValueTypeError)
			return palValue;

		// comma
		if(interpreter->pc->type == TokenComma)
		{
			++interpreter->pc;

			// flip x value
			fxValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
			if(fxValue.type == ValueTypeError)
				return fxValue;

			// comma
			if(interpreter->pc->type == TokenComma)
			{
				++interpreter->pc;

				// flip y value
				fyValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
				if(fyValue.type == ValueTypeError)
					return fyValue;

				// comma
				if(interpreter->pc->type == TokenComma)
				{
					++interpreter->pc;

					// priority value
					priValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
					if(priValue.type == ValueTypeError)
						return priValue;

					// comma
					if(interpreter->pc->type == TokenComma)
					{
						++interpreter->pc;

						// size value
						sValue = itp_evaluateOptionalNumericExpression(core, 0, 3);
						if(sValue.type == ValueTypeError)
							return sValue;
					}
				}
			}
		}

		// bracket close
		if(interpreter->pc->type != TokenBracketClose)
			return val_makeError(ErrorSyntax);
		interpreter->pc++;

		if(interpreter->pass == PassRun)
		{
			if(palValue.type != ValueTypeNull)
				resultAttr.palette = palValue.v.floatValue;
			if(fxValue.type != ValueTypeNull)
				resultAttr.flipX = fxValue.v.floatValue;
			if(fyValue.type != ValueTypeNull)
				resultAttr.flipY = fyValue.v.floatValue;
			if(priValue.type != ValueTypeNull)
				resultAttr.priority = priValue.v.floatValue;
			if(sValue.type != ValueTypeNull)
				resultAttr.size = sValue.v.floatValue;
		}

		struct TypedValue resultValue;
		resultValue.type = ValueTypeFloat;
		resultValue.v.floatValue = resultAttr.value;
		return resultValue;
	}
	else
	{
		return itp_evaluateNumericExpression(core, 0, 255);
	}
}

// struct TypedValue itp_evaluateDisplayAttributes(struct Core *core, union DisplayAttributes oldAttr)
// {
//     struct Interpreter *interpreter = core->interpreter;
//     if (interpreter->pc->type == TokenBracketOpen)
//     {
//         // bracket open
//         interpreter->pc++;

//         union DisplayAttributes resultAttr = oldAttr;

//         struct TypedValue sValue = {ValueTypeNull, 0};
//         struct TypedValue bg0Value = {ValueTypeNull, 0};
//         struct TypedValue bg1Value = {ValueTypeNull, 0};
//         struct TypedValue bg2Value = {ValueTypeNull, 0};
//         struct TypedValue bg3Value = {ValueTypeNull, 0};
//         struct TypedValue bg0SizeValue = {ValueTypeNull, 0};
//         struct TypedValue bg1SizeValue = {ValueTypeNull, 0};
//         struct TypedValue bg2SizeValue = {ValueTypeNull, 0};
//         struct TypedValue bg3SizeValue = {ValueTypeNull, 0};

//         // sprites value
//         sValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
//         if (sValue.type == ValueTypeError) return sValue;

//         // comma
//         if (interpreter->pc->type == TokenComma)
//         {
//             ++interpreter->pc;

//             // bg0 value
//             bg0Value = itp_evaluateOptionalNumericExpression(core, -1, 1);
//             if (bg0Value.type == ValueTypeError) return bg0Value;

//             // comma
//             if (interpreter->pc->type == TokenComma)
//             {
//                 ++interpreter->pc;

//                 // bg1 value
//                 bg1Value = itp_evaluateOptionalNumericExpression(core, -1, 1);
//                 if (bg1Value.type == ValueTypeError) return bg1Value;

//                 // comma
//                 if (interpreter->pc->type == TokenComma)
//                 {
//                     ++interpreter->pc;

//                     // bg0 cell size value
//                     bg0SizeValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
//                     if (bg0SizeValue.type == ValueTypeError) return bg0SizeValue;

//                     // comma
//                     if (interpreter->pc->type == TokenComma)
//                     {
//                         ++interpreter->pc;

//                         // bg1 cell size value
//                         bg1SizeValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
//                         if (bg1SizeValue.type == ValueTypeError) return bg1SizeValue;

//                         // comma
//                         if (interpreter->pc->type == TokenComma)
//                         {
//                             ++interpreter->pc;

//                             // bg2 cell size value
//                             bg1SizeValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
//                             if (bg1SizeValue.type == ValueTypeError) return bg1SizeValue;
//                         }
//                     }
//                 }
//             }
//         }

//         // bracket close
//         if (interpreter->pc->type != TokenBracketClose) return val_makeError(ErrorSyntax);
//         interpreter->pc++;

//         if (interpreter->pass == PassRun)
//         {
//             if (sValue.type != ValueTypeNull) resultAttr.spritesEnabled = sValue.v.floatValue;
//             if (bg0Value.type != ValueTypeNull) resultAttr.planeAEnabled = bg0Value.v.floatValue;
//             if (bg1Value.type != ValueTypeNull) resultAttr.planeBEnabled = bg1Value.v.floatValue;
//             if (bg0SizeValue.type != ValueTypeNull) resultAttr.planeACellSize = bg0SizeValue.v.floatValue;
//             if (bg1SizeValue.type != ValueTypeNull) resultAttr.planeBCellSize = bg1SizeValue.v.floatValue;
//         }

//         struct TypedValue resultValue;
//         resultValue.type = ValueTypeFloat;
//         resultValue.v.floatValue = resultAttr.value;
//         return resultValue;
//     }
//     else
//     {
//         return itp_evaluateNumericExpression(core, 0, 255);
//     }
// }

struct TypedValue itp_evaluateLFOAttributes(struct Core *core, union LFOAttributes oldAttr)
{
	struct Interpreter *interpreter = core->interpreter;
	if(interpreter->pc->type == TokenBracketOpen)
	{
		// bracket open
		interpreter->pc++;

		union LFOAttributes resultAttr = oldAttr;

		struct TypedValue wavValue = {ValueTypeNull, 0};
		struct TypedValue invValue = {ValueTypeNull, 0};
		struct TypedValue envValue = {ValueTypeNull, 0};
		struct TypedValue triValue = {ValueTypeNull, 0};

		// wave value
		wavValue = itp_evaluateOptionalNumericExpression(core, 0, 3);
		if(wavValue.type == ValueTypeError)
			return wavValue;

		// comma
		if(interpreter->pc->type == TokenComma)
		{
			++interpreter->pc;

			// invert value
			invValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
			if(invValue.type == ValueTypeError)
				return invValue;

			// comma
			if(interpreter->pc->type == TokenComma)
			{
				++interpreter->pc;

				// env mode value
				envValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
				if(envValue.type == ValueTypeError)
					return envValue;

				// comma
				if(interpreter->pc->type == TokenComma)
				{
					++interpreter->pc;

					// trigger value
					triValue = itp_evaluateOptionalNumericExpression(core, -1, 1);
					if(triValue.type == ValueTypeError)
						return triValue;
				}
			}
		}

		// bracket close
		if(interpreter->pc->type != TokenBracketClose)
			return val_makeError(ErrorSyntax);
		interpreter->pc++;

		if(interpreter->pass == PassRun)
		{
			if(wavValue.type != ValueTypeNull)
				resultAttr.wave = wavValue.v.floatValue;
			if(invValue.type != ValueTypeNull)
				resultAttr.invert = invValue.v.floatValue;
			if(envValue.type != ValueTypeNull)
				resultAttr.envMode = envValue.v.floatValue;
			if(triValue.type != ValueTypeNull)
				resultAttr.trigger = triValue.v.floatValue;
		}

		struct TypedValue resultValue;
		resultValue.type = ValueTypeFloat;
		resultValue.v.floatValue = resultAttr.value;
		return resultValue;
	}
	else
	{
		return itp_evaluateNumericExpression(core, 0, 255);
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdbool.h>
#include <string.h>

enum ErrorCode lab_pushLabelStackItem(struct Interpreter *interpreter, enum LabelType type, struct Token *token)
{
	if(interpreter->numLabelStackItems >= MAX_LABEL_STACK_ITEMS)
		return ErrorStackOverflow;
	struct LabelStackItem *item = &interpreter->labelStackItems[interpreter->numLabelStackItems];
	item->type = type;
	item->token = token;
	interpreter->numLabelStackItems++;
	return ErrorNone;
}

struct LabelStackItem *lab_popLabelStackItem(struct Interpreter *interpreter)
{
	if(interpreter->numLabelStackItems > 0)
	{
		interpreter->numLabelStackItems--;
		return &interpreter->labelStackItems[interpreter->numLabelStackItems];
	}
	return NULL;
}

struct LabelStackItem *lab_peekLabelStackItem(struct Interpreter *interpreter)
{
	if(interpreter->numLabelStackItems > 0)
	{
		return &interpreter->labelStackItems[interpreter->numLabelStackItems - 1];
	}
	return NULL;
}

struct LabelStackItem *lab_searchLabelStackItem(struct Interpreter *interpreter, enum LabelType types[], int numTypes)
{
	int i = interpreter->numLabelStackItems - 1;
	while(i >= 0)
	{
		struct LabelStackItem *item = &interpreter->labelStackItems[i];
		for(int j = 0; j < numTypes; j++)
		{
			if(item->type == types[j])
			{
				return item;
			}
		}
		--i;
	}
	return NULL;
}

static bool lab_isNameCharacter(char character)
{
	return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
	       (character >= '0' && character <= '9') || character == '_';
}

void lab_getStackItemName(struct Interpreter *interpreter, const struct LabelStackItem *item, char *buffer,
	size_t bufferSize)
{
	if(bufferSize == 0)
		return;
	buffer[0] = '\0';

	// the program was freed
	if(!item || !item->token || !interpreter->sourceCode || item->token->sourcePosition <= 0)
		return;

	// scan backwards
	const char *sourceCode = interpreter->sourceCode;
	const char *end = &sourceCode[item->token->sourcePosition];
	const char *start = end;
	while(start > sourceCode && lab_isNameCharacter(start[-1]))
		--start;

	size_t length = (size_t)(end - start);
	if(length > bufferSize - 1)
		length = bufferSize - 1;
	memcpy(buffer, start, length);
	buffer[length] = '\0';
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
#include <stdlib.h>
#include <string.h>

struct RCString *rcstring_new(const char *chars, size_t len)
{
	size_t size = sizeof(struct RCString) + len;
	struct RCString *string = malloc(size);
	if(string)
	{
		string->refCount = 1; // retain
		if(chars)
		{
			// for (size_t i = 0; i < len; i++)
			// {
			// 	string->chars[i] = uppercaseChar(chars[i]);
			// }
			memcpy(string->chars, chars, len);
		}
		string->chars[len] = 0; // end of string
	}
	return string;
}

void rcstring_retain(struct RCString *string)
{
	string->refCount++;
}

void rcstring_release(struct RCString *string)
{
	string->refCount--;
	if(string->refCount == 0)
	{
		free((void *)string);
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
#include <stdlib.h>
#include <string.h>

const char *uppercaseString(const char *source)
{
	size_t len = strlen(source);
	char *buffer = malloc(len + 1);
	if(buffer)
	{
		const char *sourceChar = source;
		char *destChar = buffer;
		char finalChar = 0;
		while(*sourceChar)
		{
			finalChar = *sourceChar++;
			if(finalChar >= 'a' && finalChar <= 'z')
			{
				finalChar -= 32;
			}
			*destChar++ = finalChar;
		}
		*destChar = 0;
	}
	return buffer;
}

#if defined(__ANDROID__)
char uppercaseChar(const char sourceChar)
#else
const char uppercaseChar(const char sourceChar)
#endif
{
	char finalChar = sourceChar;
	if(finalChar >= 'a' && finalChar <= 'z')
	{
		finalChar -= 32;
	}
	return finalChar;
}

const char *lineString(const char *source, int pos)
{
	const char *start = &source[pos];
	const char *end = &source[pos];
	while(start - 1 >= source && *(start - 1) != '\n')
	{
		start--;
	}
	while(*(end + 1) != 0 && *end != '\n' && *end != 0)
	{
		end++;
	}
	if(end > start)
	{
		while(*start == ' ')
			start++;
		while(*end == ' ')
			end--;
		size_t len = end - start;
		char *buffer = malloc(len + 1);
		if(buffer)
		{
			strncpy(buffer, start, len);
			buffer[len] = 0;
			return buffer;
		}
	}
	return NULL;
}

int lineNumber(const char *source, int pos)
{
	int line = 1;
	for(int i = 0; i < pos; i++)
	{
		if(source[i] == '\n')
		{
			line++;
		}
	}
	return line;
}

void stringConvertCopy(char *dest, const char *source, size_t length)
{
	char *currDstChar = dest;
	for(int i = 0; i < length; i++)
	{
		char currSrcChar = source[i];
		if(currSrcChar != '\r')
		{
			*currDstChar = currSrcChar;
			currDstChar++;
		}
	}
	*currDstChar = 0;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


const char *TokenStrings[] = {
	NULL,

	NULL,
	NULL,
	NULL,
	NULL,
	NULL,

// Signs
	":",
	",",
	";",
	"'",
	NULL,

// Operators
	"=",
	">=",
	"<=",
	"<>",
	">",
	"<",
	"(",
	")",
	"+",
	"-",
	"*",
	"/",
	"\\",
	"^",
	"AND",
	"NOT",
	"OR",
	"XOR",
	"MOD",

// Commands/Functions
	"ABS",
	"ADD",
	"ASC",
	"ASSERT",
	"ATAN",
	"ATTR",
	"BG",
	"BIN$",
// "BUTTON",
	"CALL",
	"CELL.A",
	"CELL.C",
	"CELL",
	"CHAR",
	"CHR$",
	"CLS",
	"CLW",
	"COLOR",
	"COPY",
	"COS",
	"CURSOR.X",
	"CURSOR.Y",
	"DATA",
	"DEC",
	"DIM",
// "DISPLAY",
//"DOWN",
	"DO",
	"ELSE",
	"END",
	"ENVELOPE",
	"EXIT",
	"EXP",
	"FILE$",
	"FILES",
	"FILL",
	"FLIP",
	"FONT",
	"FOR",
	"FSIZE",
//"GAMEPAD",
	"GLOBAL",
	"GOSUB",
	"GOTO",
	"HEX$",
	"HIT",
	"IF",
	"INC",
	"INKEY$",
	"INPUT",
	"INSTR",
	"INT",
	"KEYBOARD",
	"LEFT$",
//"LEFT",
	"LEN",
	"LET",
	"LFO.A",
	"LFO",
	"LOAD",
	"LOCATE",
	"LOG",
	"LOOP",
	"MAX",
	"MCELL.A",
	"MCELL.C",
	"MCELL",
	"MID$",
	"MIN",
	"CLAMP",
	"MUSIC",
	"NEXT",
	"NUMBER",
	"OFF",
	"ON",
	"PALETTE",
	"PAL",
	"PAUSE",
	"PEEKL",
	"PEEKW",
	"PEEK",
	"PI",
	"PLAY",
	"POKEL",
	"POKEW",
	"POKE",
	"PRINT",
	"PRIO",
	"RANDOMIZE",
	"RASTER",
	"READ",
	"SKIP",
	"REPEAT",
	"RESTORE",
	"RETURN",
	"RIGHT$",
//"RIGHT",
	"RND",
	"ROL",
	"ROM",
	"ROR",
	"SAVE",
	"SCROLL.X",
	"SCROLL.Y",
	"SCROLL",
	"SGN",
	"SIN",
	"SIZE",
	"SOUND",
	"SOURCE",
	"SPRITE.A",
	"SPRITE.C",
	"SPRITE.X",
	"SPRITE.Y",
	"SPRITE",
	"SQR",
	"STEP",
	"STOP",
	"STR$",
	"SUB",
	"SWAP",
	"SYSTEM",
	"TAN",
	"TAP",
	"TEXT",
	"THEN",
	"TIMER",
	"TINT",
//"TOUCHSCREEN",
	"TOUCH.PX",
	"TOUCH.PY",
	"TOUCH.TAP",
	"TOUCH.DRAG",
	"TOUCH.LONG",
	"TOUCH.CHANGE",
	"TOUCH.X",
	"TOUCH.Y",
	"TOUCH",
	"TO",
	"TRACE",
	"TRACK",
	"UBOUND",
	"UNTIL",
//"UP",
	"VAL",
	"VBL",
	"VIEW",
	"VOLUME",
	"WAIT",
	"WAVE",
	"WEND",
	"WHILE",
	"WINDOW.X",
	"WINDOW.Y",
	"WINDOW.W",
	"WINDOW.H",
	"WINDOW",

	"SHOWN.W",
	"SHOWN.H",
	"SAFE.L",
	"SAFE.T",
	"SAFE.R",
	"SAFE.B",

	"PARTICLE",
	"EMITTER",
	"AT",
	"COMPAT",
	"EASE",
	"MESSAGE",
	"DMA",
	"CEIL",
	"FLOOR",
	"HAPTIC",
	"LERP",
	"THUMBNAIL",

// Reserved Keywords
	NULL,
// "ANIM",
// "CLOSE",
// "DECLARE",
// "DEF",
// "FLASH",
// "FN",
// "FUNCTION",
// "LBOUND",
// "OPEN",
// "OUTPUT",
// "SHARED",
// "STATIC",
// "TEMPO",
// "VOICE",
// "WRITE",

	NULL
};
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdlib.h>
#include <string.h>

struct CoreError tok_tokenizeProgram(struct Tokenizer *tokenizer, const char *sourceCode)
{
	return tok_tokenizeUppercaseProgram(tokenizer, sourceCode);
}

struct CoreError tok_tokenizeUppercaseProgram(struct Tokenizer *tokenizer, const char *sourceCode)
{
	const char *character = sourceCode;

	// PROGRAM

	while(*character && *character != '#')
	{
		int tokenSourcePosition = (int)(character - sourceCode);
		if(tokenizer->numTokens >= MAX_TOKENS - 1)
		{
			return err_makeCoreError(ErrorTooManyTokens, tokenSourcePosition, -1);
		}
		struct Token *token = &tokenizer->tokens[tokenizer->numTokens];
		token->sourcePosition = tokenSourcePosition;

		// line break \n or \n\r
		if(*character == '\n')
		{
			token->type = TokenEol;
			tokenizer->numTokens++;
			character++;
			if(*character == '\r')
			{
				character++;
			}
			continue;
		}

		// line break \r or \r\n
		if(*character == '\r')
		{
			token->type = TokenEol;
			tokenizer->numTokens++;
			character++;
			if(*character == '\n')
			{
				character++;
			}
			continue;
		}

		// space
		if(*character == ' ' || *character == '\t')
		{
			character++;
			continue;
		}

		if(*character == ':')
		{
			token->type = TokenEol;
			tokenizer->numTokens++;
			character++;
			continue;
		}

		// string
		if(*character == '"')
		{
			character++;
			const char *firstCharacter = character;
			while(*character && *character != '"')
			{
				if(*character == '\n')
				{
					return err_makeCoreError(ErrorUnterminatedString, (int)(character - sourceCode), -1);
				}
				else if(*character < 0)
				{
					return err_makeCoreError(ErrorUnexpectedCharacter, (int)(character - sourceCode), -1);
				}
				character++;
			}
			int len = (int)(character - firstCharacter);
			struct RCString *string = rcstring_new(firstCharacter, len);
			if(!string)
				return err_makeCoreError(ErrorOutOfMemory, tokenSourcePosition, -1);
			token->type = TokenString;
			token->stringValue = string;
			tokenizer->numTokens++;
			character++;
			continue;
		}

		// number
		if(strchr(CharSetDigits, *character))
		{
			float number = 0;
			int afterDot = 0;
			while(*character)
			{
				if(strchr(CharSetDigits, *character))
				{
					int digit = (int)*character - (int)'0';
					if(afterDot == 0)
					{
						number *= 10;
						number += digit;
					}
					else
					{
						number += (float)digit / afterDot;
						afterDot *= 10;
					}
					character++;
				}
				else if(*character == '.' && afterDot == 0)
				{
					afterDot = 10;
					character++;
				}
				else
				{
					break;
				}
			}
			token->type = TokenFloat;
			token->floatValue = number;
			tokenizer->numTokens++;
			continue;
		}

		// hex number
		if(*character == '$')
		{
			character++;
			int number = 0;
			while(*character)
			{
				char *spos = strchr(CharSetHex, uppercaseChar(*character));
				if(spos)
				{
					int digit = (int)(spos - CharSetHex);
					number <<= 4;
					number += digit;
					character++;
				}
				else
				{
					break;
				}
			}
			token->type = TokenFloat;
			token->floatValue = number;
			tokenizer->numTokens++;
			continue;
		}

		// bin number
		if(*character == '%')
		{
			character++;
			int number = 0;
			while(*character)
			{
				if(*character == '0' || *character == '1')
				{
					int digit = *character - '0';
					number <<= 1;
					number += digit;
					character++;
				}
				else
				{
					break;
				}
			}
			token->type = TokenFloat;
			token->floatValue = number;
			tokenizer->numTokens++;
			continue;
		}

		// Keyword
		enum TokenType foundKeywordToken = TokenUndefined;
		for(int i = 0; i < Token_count; i++)
		{
			const char *keyword = TokenStrings[i];
			if(keyword)
			{
				size_t keywordLen = strlen(keyword);
				int keywordIsAlphaNum = strchr(CharSetAlphaNum, keyword[0]) != NULL;
				for(int pos = 0; pos <= keywordLen; pos++)
				{
					char textCharacter = uppercaseChar(character[pos]);

					if(pos < keywordLen)
					{
						char symbCharacter = keyword[pos];
						if(symbCharacter != textCharacter)
						{
							// not matching
							break;
						}
					}
					else if(keywordIsAlphaNum && textCharacter && strchr(CharSetAlphaNum, textCharacter))
					{
						// matching, but word is longer, so seems to be an identifier
						break;
					}
					else
					{
						// symbol found!
						foundKeywordToken = i;
						character += keywordLen;
						break;
					}
				}
				if(foundKeywordToken != TokenUndefined)
				{
					break;
				}
			}
		}
		if(foundKeywordToken != TokenUndefined)
		{
			if(foundKeywordToken == TokenApostrophe)
			{
				// comment, skip until end of line
				while(*character)
				{
					if(*character < 0)
					{
						return err_makeCoreError(ErrorUnexpectedCharacter, (int)(character - sourceCode), -1);
					}
					if(*character == '\n')
					{
						character++;
						break;
					}
					character++;
				}
			}
			else if(foundKeywordToken > Token_reserved)
			{
				return err_makeCoreError(ErrorReservedKeyword, tokenSourcePosition, -1);
			}
			token->type = foundKeywordToken;
			tokenizer->numTokens++;
			continue;
		}

		// Symbol
		if(strchr(CharSetLetters, uppercaseChar(*character)))
		{
			const char *firstCharacter = character;
			char isString = 0;
			while(*character)
			{
				if(strchr(CharSetAlphaNum, uppercaseChar(*character)))
				{
					character++;
				}
				else
				{
					if(*character == '$')
					{
						isString = 1;
						character++;
					}
					break;
				}
			}
			if(tokenizer->numSymbols >= MAX_SYMBOLS)
			{
				return err_makeCoreError(ErrorTooManySymbols, tokenSourcePosition, -1);
			}
			int len = (int)(character - firstCharacter);
			if(len >= SYMBOL_NAME_SIZE)
			{
				return err_makeCoreError(ErrorSymbolNameTooLong, tokenSourcePosition, -1);
			}
			char symbolName[SYMBOL_NAME_SIZE];
			for(size_t i = 0; i < len; i++)
			{
				symbolName[i] = uppercaseChar(firstCharacter[i]);
			}
			// memcpy(symbolName, firstCharacter, len);
			symbolName[len] = 0;
			int symbolIndex = -1;
			// find existing symbol
			for(int i = 0; i < MAX_SYMBOLS && tokenizer->symbols[i].name[0] != 0; i++)
			{
				if(strcmp(symbolName, tokenizer->symbols[i].name) == 0)
				{
					symbolIndex = i;
					break;
				}
			}
			if(symbolIndex == -1)
			{
				// add new symbol
				strcpy(tokenizer->symbols[tokenizer->numSymbols].name, symbolName);
				symbolIndex = tokenizer->numSymbols++;
			}
			if(isString)
			{
				token->type = TokenStringIdentifier;
			}
			else if(*character == ':')
			{
				token->type = TokenLabel;
				character++;
				enum ErrorCode errorCode = tok_setJumpLabel(tokenizer, symbolIndex, token + 1);
				if(errorCode != ErrorNone)
					return err_makeCoreError(errorCode, tokenSourcePosition, -1);

				token->symbolIndex = symbolIndex;
				tokenizer->numTokens++;

				int tokenSourcePosition = (int)(character - sourceCode);
				if(tokenizer->numTokens >= MAX_TOKENS - 1)
				{
					return err_makeCoreError(ErrorTooManyTokens, tokenSourcePosition, -1);
				}
				token = &tokenizer->tokens[tokenizer->numTokens];
				token->sourcePosition = tokenSourcePosition;
				token->type = TokenEol;
				tokenizer->numTokens++;
				continue;
			}
			else
			{
				token->type = TokenIdentifier;
				if(tokenizer->numTokens > 0 && tokenizer->tokens[tokenizer->numTokens - 1].type == TokenSUB)
				{
					enum ErrorCode errorCode = tok_setSub(tokenizer, symbolIndex, token + 1);
					if(errorCode != ErrorNone)
						return err_makeCoreError(errorCode, tokenSourcePosition, -1);
				}
			}
			token->symbolIndex = symbolIndex;
			tokenizer->numTokens++;
			continue;
		}

		// Unexpected character
		return err_makeCoreError(ErrorUnexpectedCharacter, tokenSourcePosition, -1);
	}

	// add EOL to the end
	struct Token *token = &tokenizer->tokens[tokenizer->numTokens];
	token->sourcePosition = (int)(character - sourceCode);
	token->type = TokenEol;
	tokenizer->numTokens++;

	return err_noCoreError();
}

void tok_freeTokens(struct Tokenizer *tokenizer)
{
	// Free string tokens
	for(int i = 0; i < tokenizer->numTokens; i++)
	{
		struct Token *token = &tokenizer->tokens[i];
		if(token->type == TokenString)
		{
			rcstring_release(token->stringValue);
		}
	}
	memset(tokenizer, 0, sizeof(struct Tokenizer));
}

struct JumpLabelItem *tok_getJumpLabel(struct Tokenizer *tokenizer, int symbolIndex)
{
	struct JumpLabelItem *item = &tokenizer->jumpLabelItems[symbolIndex];
	if(item->token != NULL)
	{
		return item;
	}
	return NULL;
}

enum ErrorCode tok_setJumpLabel(struct Tokenizer *tokenizer, int symbolIndex, struct Token *token)
{
	if(tok_getJumpLabel(tokenizer, symbolIndex) != NULL)
	{
		return ErrorLabelAlreadyDefined;
	}
	if(tokenizer->numJumpLabelItems >= MAX_JUMP_LABEL_ITEMS)
	{
		return ErrorTooManyLabels;
	}
	struct JumpLabelItem *item = &tokenizer->jumpLabelItems[symbolIndex];
	item->symbolIndex = symbolIndex;
	item->token = token;
	tokenizer->numJumpLabelItems++;
	return ErrorNone;
}

struct SubItem *tok_getSub(struct Tokenizer *tokenizer, int symbolIndex)
{
	struct SubItem *item;
	for(int i = 0; i < tokenizer->numSubItems; i++)
	{
		item = &tokenizer->subItems[i];
		if(item->symbolIndex == symbolIndex)
		{
			return item;
		}
	}
	return NULL;
}

enum ErrorCode tok_setSub(struct Tokenizer *tokenizer, int symbolIndex, struct Token *token)
{
	if(tok_getSub(tokenizer, symbolIndex) != NULL)
	{
		return ErrorSubAlreadyDefined;
	}
	if(tokenizer->numSubItems >= MAX_SUB_ITEMS)
	{
		return ErrorTooManySubprograms;
	}
	struct SubItem *item = &tokenizer->subItems[tokenizer->numSubItems];
	item->symbolIndex = symbolIndex;
	item->token = token;
	tokenizer->numSubItems++;
	return ErrorNone;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


union Value ValueDummy = {0};

struct TypedValue val_makeError(enum ErrorCode errorCode)
{
	struct TypedValue value;
	value.type = ValueTypeError;
	value.v.errorCode = errorCode;
	return value;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdlib.h>
#include <string.h>

void var_invalidateLookupCaches(struct Interpreter *interpreter)
{
	// A new variable may shadow what an identifier token resolved to earlier
	if(++interpreter->varShadowEpoch == 0)
	{
		interpreter->varShadowEpoch = 1;
		struct Tokenizer *tokenizer = &interpreter->tokenizer;
		for(int i = 0; i < tokenizer->numTokens; i++)
		{
			tokenizer->tokens[i].varCacheSlot = -1;
		}
	}
}

struct SimpleVariable *var_getSimpleVariable(struct Interpreter *interpreter, int symbolIndex, int subLevel)
{
	struct SimpleVariable *variable = NULL;
	for(int i = interpreter->numSimpleVariables - 1; i >= 0; i--)
	{
		variable = &interpreter->simpleVariables[i];
		if(variable->symbolIndex == symbolIndex &&
		   (variable->subLevel == subLevel || variable->subLevel == SUB_LEVEL_GLOBAL))
		{
			// variable found
			return variable;
		}
	}
	return NULL;
}

struct SimpleVariable *var_createSimpleVariable(struct Interpreter *interpreter, enum ErrorCode *errorCode, int symbolIndex, int subLevel, enum ValueType type, union Value *valueReference)
{
	if(interpreter->numSimpleVariables >= MAX_SIMPLE_VARIABLES)
	{
		*errorCode = ErrorOutOfMemory;
		return NULL;
	}
	if(subLevel > 127)
	{
		*errorCode = ErrorStackOverflow;
		return NULL;
	}
	struct SimpleVariable *variable = &interpreter->simpleVariables[interpreter->numSimpleVariables];
	interpreter->numSimpleVariables++;
	var_invalidateLookupCaches(interpreter);
	memset(variable, 0, sizeof(struct SimpleVariable));
	variable->symbolIndex = symbolIndex;
	variable->subLevel = subLevel;
	variable->type = type;
	if(valueReference)
	{
		variable->isReference = -1;
		variable->v.reference = valueReference;
	}
	else
	{
		variable->isReference = 0;
		if(type == ValueTypeString)
		{
			// assign global NullString
			variable->v.stringValue = interpreter->nullString;
			rcstring_retain(variable->v.stringValue);
		}
	}
	return variable;
}

void var_freeSimpleVariables(struct Interpreter *interpreter, int minSubLevel)
{
	for(int i = interpreter->numSimpleVariables - 1; i >= 0; i--)
	{
		struct SimpleVariable *variable = &interpreter->simpleVariables[i];
		if(variable->subLevel < minSubLevel)
		{
			break;
		}
		else
		{
			if(!variable->isReference && variable->type == ValueTypeString)
			{
				rcstring_release(variable->v.stringValue);
			}
			interpreter->numSimpleVariables--;
		}
	}
}

struct ArrayVariable *var_getArrayVariable(struct Interpreter *interpreter, int symbolIndex, int subLevel)
{
	struct ArrayVariable *variable = NULL;
	for(int i = interpreter->numArrayVariables - 1; i >= 0; i--)
	{
		variable = &interpreter->arrayVariables[i];
		if(variable->symbolIndex == symbolIndex &&
		   (variable->subLevel == subLevel || variable->subLevel == SUB_LEVEL_GLOBAL))
		{
			// variable found
			return variable;
		}
	}
	return NULL;
}

union Value *var_getArrayValue(struct Interpreter *interpreter, struct ArrayVariable *variable, int *indices)
{
	int offset = 0;
	int factor = 1;
	for(int i = variable->numDimensions - 1; i >= 0; i--)
	{
		offset += indices[i] * factor;
		factor *= variable->dimensionSizes[i];
	}
	union Value *value = &variable->values[offset];
	if(variable->type == ValueTypeString && !value->stringValue)
	{
		// string variable was still uninitialized, assign global NullString
		value->stringValue = interpreter->nullString;
		rcstring_retain(value->stringValue);
	}
	return value;
}

struct ArrayVariable *var_dimVariable(struct Interpreter *interpreter, enum ErrorCode *errorCode, int symbolIndex, int numDimensions, int *dimensionSizes)
{
	if(var_getArrayVariable(interpreter, symbolIndex, interpreter->subLevel))
	{
		*errorCode = ErrorArrayAlreadyDimensionized;
		return NULL;
	}
	if(var_getSimpleVariable(interpreter, symbolIndex, interpreter->subLevel))
	{
		*errorCode = ErrorVariableAlreadyUsed;
		return NULL;
	}
	if(interpreter->numArrayVariables >= MAX_ARRAY_VARIABLES)
	{
		*errorCode = ErrorOutOfMemory;
		return NULL;
	}
	struct ArrayVariable *variable = &interpreter->arrayVariables[interpreter->numArrayVariables];
	interpreter->numArrayVariables++;
	var_invalidateLookupCaches(interpreter);
	memset(variable, 0, sizeof(struct ArrayVariable));
	variable->symbolIndex = symbolIndex;
	variable->subLevel = interpreter->subLevel;
	variable->isReference = 0;
	variable->numDimensions = numDimensions;
	size_t size = 1;
	for(int i = 0; i < numDimensions; i++)
	{
		size *= dimensionSizes[i];
		variable->dimensionSizes[i] = dimensionSizes[i];
	}
	if(size > MAX_ARRAY_SIZE)
	{
		*errorCode = ErrorOutOfMemory;
		return NULL;
	}
	variable->values = calloc(size, sizeof(union Value));
	if(!variable->values)
		exit(EXIT_FAILURE);

	variable->numValues = (int)size;
	return variable;
}

struct ArrayVariable *var_createArrayVariable(struct Interpreter *interpreter, enum ErrorCode *errorCode, int symbolIndex, int subLevel, struct ArrayVariable *arrayReference)
{
	if(interpreter->numArrayVariables >= MAX_ARRAY_VARIABLES)
	{
		*errorCode = ErrorOutOfMemory;
		return NULL;
	}
	if(subLevel > 127)
	{
		*errorCode = ErrorStackOverflow;
		return NULL;
	}
	struct ArrayVariable *variable = &interpreter->arrayVariables[interpreter->numArrayVariables];
	interpreter->numArrayVariables++;
	var_invalidateLookupCaches(interpreter);
	memset(variable, 0, sizeof(struct ArrayVariable));
	variable->symbolIndex = symbolIndex;
	variable->subLevel = subLevel;
	variable->isReference = -1;
	variable->type = arrayReference->type;
	int numDimensions = arrayReference->numDimensions;
	variable->numDimensions = numDimensions;
	for(int i = 0; i < numDimensions; i++)
	{
		variable->dimensionSizes[i] = arrayReference->dimensionSizes[i];
	}
	variable->values = arrayReference->values;
	return variable;
}

void var_freeArrayVariables(struct Interpreter *interpreter, int minSubLevel)
{
	for(int i = interpreter->numArrayVariables - 1; i >= 0; i--)
	{
		struct ArrayVariable *variable = &interpreter->arrayVariables[i];
		if(variable->subLevel < minSubLevel)
		{
			break;
		}
		else
		{
			if(!variable->isReference)
			{
				if(variable->type == ValueTypeString)
				{
					int numElements = 1;
					for(int di = 0; di < variable->numDimensions; di++)
					{
						numElements *= variable->dimensionSizes[di];
					}
					for(int ei = 0; ei < numElements; ei++)
					{
						union Value *value = &variable->values[ei];
						if(value->stringValue)
						{
							rcstring_release(value->stringValue);
						}
					}
				}
				free(variable->values);
				variable->values = NULL;
			}
			interpreter->numArrayVariables--;
		}
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <math.h>

#define SOUND_SIZE 8
#define PATTERN_SIZE 4
#define ROW_SIZE 3

#define PATTERNS_OFFSET (NUM_SOUNDS * SOUND_SIZE)
#define TRACKS_OFFSET (PATTERNS_OFFSET + NUM_PATTERNS * PATTERN_SIZE)

struct TrackRow
{
	int note;
	int sound;
	int volume;
	int command;
	int parameter;
};

void audlib_updateMusic(struct AudioLib *lib);
void audlib_updateTrack(struct AudioLib *lib, int voiceIndex);
void audlib_setPitch(struct Voice *voice, float pitch);
bool audlib_isPatternEmpty(struct AudioLib *lib, int sourceAddress, int pattern);
int audlib_getLoopStart(struct AudioLib *lib, int sourceAddress, int pattern);
int audlib_getLoop(struct AudioLib *lib, int sourceAddress, int pattern, int param);
int audlib_getTrack(struct AudioLib *lib, int sourceAddress, int pattern, int voice);
struct TrackRow audlib_getTrackRow(struct AudioLib *lib, int sourceAddress, int track, int row);
void audlib_playRow(struct AudioLib *lib, struct ComposerPlayer *player, int track, int voice);
void audlib_command(struct AudioLib *lib, struct Voice *voice, struct ComposerPlayer *player, int command, int parameter);

void audlib_play(struct AudioLib *lib, int voiceIndex, float pitch, int len, int sound)
{
	struct Core *core = lib->core;
	struct Voice *voice = &core->machine->audioRegisters.voices[voiceIndex];

	audlib_setPitch(voice, pitch);

	if(sound != -1)
	{
		audlib_copySound(lib, lib->sourceAddress, sound, voiceIndex);
	}

	if(len != -1)
	{
		voice->length = len;
		voice->attr.timeout = (len > 0) ? 1 : 0;
	}
	voice->status.init = 1;
	voice->status.gate = 1;

	machine_enableAudio(core);
}

void audlib_copySound(struct AudioLib *lib, int sourceAddress, int sound, int voiceIndex)
{
	int addr = sourceAddress + sound * 8;
	int dest = 0xFF40 + voiceIndex * sizeof(struct Voice) + 4;
	for(int i = 0; i < 8; i++)
	{
		int peek = machine_peek(lib->core, addr++);
		machine_poke(lib->core, dest++, peek);
	}
	lib->core->interpreter->cycles += 8;
}

void audlib_playMusic(struct AudioLib *lib, int startPattern)
{
	struct ComposerPlayer *player = &lib->musicPlayer;
	player->sourceAddress = lib->sourceAddress;
	player->index = startPattern;
	player->tick = -1;
	player->row = 0;
	player->speed = 8;
	player->willBreak = false;

	machine_enableAudio(lib->core);
}

void audlib_playTrack(struct AudioLib *lib, int track, int voiceIndex)
{
	struct ComposerPlayer *player = &lib->trackPlayers[voiceIndex];
	player->sourceAddress = lib->sourceAddress;
	player->index = track;
	player->tick = -1;
	player->row = 0;
	player->speed = 8;
	player->willBreak = false;

	machine_enableAudio(lib->core);
}

void audlib_stopAll(struct AudioLib *lib)
{
	lib->musicPlayer.speed = 0;
	for(int i = 0; i < NUM_VOICES; i++)
	{
		struct Voice *voice = &lib->core->machine->audioRegisters.voices[i];
		voice->status.gate = 0;
		lib->trackPlayers[i].speed = 0;
	}
}

void audlib_stopVoice(struct AudioLib *lib, int voiceIndex)
{
	struct Voice *voice = &lib->core->machine->audioRegisters.voices[voiceIndex];
	voice->status.gate = 0;
	lib->trackPlayers[voiceIndex].speed = 0;
}

void audlib_update(struct AudioLib *lib)
{
	if(lib->musicPlayer.speed)
	{
		audlib_updateMusic(lib);
	}
	for(int v = 0; v < NUM_VOICES; v++)
	{
		if(lib->trackPlayers[v].speed)
		{
			audlib_updateTrack(lib, v);
		}
	}
}

void audlib_updateMusic(struct AudioLib *lib)
{
	struct ComposerPlayer *player = &lib->musicPlayer;
	if(player->tick == -1)
	{
		player->tick = 0;
	}
	else if(player->tick == 0)
	{
		if(player->willBreak)
		{
			player->row = 0;
			player->willBreak = false;
		}
		else
		{
			player->row = (player->row + 1) % NUM_TRACK_ROWS;
		}
		if(player->row == 0 && player->speed)
		{
			if(audlib_getLoop(lib, player->sourceAddress, player->index, 2) == 1)
			{
				player->speed = 0;
				return;
			}
			if(audlib_getLoop(lib, player->sourceAddress, player->index, 1) == 1)
			{
				player->index = audlib_getLoopStart(lib, player->sourceAddress, player->index);
			}
			else
			{
				int p = player->index + 1;
				if(p < NUM_PATTERNS)
				{
					if(audlib_isPatternEmpty(lib, player->sourceAddress, p))
					{
						player->speed = 0;
						return;
					}
					else
					{
						player->index = p;
					}
				}
				else
				{
					player->speed = 0;
					return;
				}
			}
		}
	}
	if(player->tick == 0)
	{
		for(int v = 0; v < NUM_VOICES; v++)
		{
			// play only if no other track is playing on that voice
			if(lib->trackPlayers[v].speed == 0)
			{
				int track = audlib_getTrack(lib, player->sourceAddress, player->index, v);
				if(track >= 0)
				{
					audlib_playRow(lib, player, track, v);
				}
			}
		}
		if(player->speed == 0)
		{
			return;
		}
	}
	player->tick = (player->tick + 1) % player->speed;
}

void audlib_updateTrack(struct AudioLib *lib, int voiceIndex)
{
	struct ComposerPlayer *player = &lib->trackPlayers[voiceIndex];
	if(player->tick == -1)
	{
		player->tick = 0;
	}
	else if(player->tick == 0)
	{
		player->row = (player->row + 1) % NUM_TRACK_ROWS;
		if(player->row == 0 || player->willBreak)
		{
			player->willBreak = false;
			player->speed = 0;
			return;
		}
	}
	if(player->tick == 0)
	{
		audlib_playRow(lib, player, player->index, voiceIndex);
		if(player->speed == 0)
		{
			return;
		}
	}
	player->tick = (player->tick + 1) % player->speed;
}

void audlib_setPitch(struct Voice *voice, float pitch)
{
	int f = 16.0 * 440.0 * pow(2.0, (pitch - 58.0) / 12.0);
	voice->frequencyLow = f & 0xFF;
	voice->frequencyHigh = f >> 8;
}

bool audlib_isPatternEmpty(struct AudioLib *lib, int sourceAddress, int pattern)
{
	for(int v = 0; v < NUM_VOICES; v++)
	{
		if(audlib_getTrack(lib, sourceAddress, pattern, v) >= 0)
		{
			return false;
		}
	}
	return true;
}

int audlib_getLoopStart(struct AudioLib *lib, int sourceAddress, int pattern)
{
	for(int p = pattern; p >= 0; p--)
	{
		if(audlib_getLoop(lib, sourceAddress, p, 0) == 1)
		{
			return p;
		}
	}
	return 0;
}

int audlib_getLoop(struct AudioLib *lib, int sourceAddress, int pattern, int param)
{
	int a = sourceAddress + PATTERNS_OFFSET + pattern * PATTERN_SIZE + param;
	return machine_peek(lib->core, a) >> 7;
}

int audlib_getTrack(struct AudioLib *lib, int sourceAddress, int pattern, int voice)
{
	int a = sourceAddress + PATTERNS_OFFSET + pattern * PATTERN_SIZE + voice;
	int track = machine_peek(lib->core, a) & 0x7F;
	if(track == 0x40)
	{
		track = -1;
	}
	return track;
}

struct TrackRow audlib_getTrackRow(struct AudioLib *lib, int sourceAddress, int track, int row)
{
	struct TrackRow trackRow;
	int a = sourceAddress + TRACKS_OFFSET + track * NUM_TRACK_ROWS * ROW_SIZE + row * ROW_SIZE;
	struct Core *core = lib->core;
	trackRow.note = machine_peek(core, a);
	int peek1 = machine_peek(core, a + 1);
	trackRow.sound = peek1 >> 4;
	trackRow.volume = peek1 & 0x0F;
	int peek2 = machine_peek(core, a + 2);
	trackRow.command = peek2 >> 4;
	trackRow.parameter = peek2 & 0x0F;
	return trackRow;
}

void audlib_playRow(struct AudioLib *lib, struct ComposerPlayer *player, int track, int voiceIndex)
{
	struct Core *core = lib->core;
	struct Voice *voice = &core->machine->audioRegisters.voices[voiceIndex];

	struct TrackRow trackRow = audlib_getTrackRow(lib, player->sourceAddress, track, player->row);
	if(trackRow.note > 0 && trackRow.note < 255)
	{
		audlib_copySound(lib, player->sourceAddress, trackRow.sound, voiceIndex);
	}
	if(trackRow.volume > 0)
	{
		voice->status.volume = trackRow.volume;
	}
	audlib_command(lib, voice, player, trackRow.command, trackRow.parameter);
	if(trackRow.note == 255)
	{
		voice->status.gate = 0;
	}
	else if(trackRow.note > 0)
	{
		audlib_setPitch(voice, trackRow.note);
		voice->status.init = 1;
		voice->status.gate = 1;
	}
}

void audlib_command(struct AudioLib *lib, struct Voice *voice, struct ComposerPlayer *player, int command, int parameter)
{
	if(command == 0 && parameter == 0)
		return;
	switch(command)
	{
	case 0x00:
		voice->status.mix = parameter & 0x03;
		break;
	case 0x01:
		voice->envA = parameter;
		break;
	case 0x02:
		voice->envD = parameter;
		break;
	case 0x03:
		voice->envS = parameter;
		break;
	case 0x04:
		voice->envR = parameter;
		break;
	case 0x05:
		voice->lfoFrequency = parameter;
		break;
	case 0x06:
		voice->lfoOscAmount = parameter;
		break;
	case 0x07:
		voice->lfoVolAmount = parameter;
		break;
	case 0x08:
		voice->lfoPWAmount = parameter;
		break;
	case 0x09:
		voice->attr.pulseWidth = parameter;
		break;
	case 0x0D:
		player->speed = 0x10 | parameter;
		break;
	case 0x0E:
		player->speed = parameter;
		break;
	case 0x0F:
		switch(parameter)
		{
		case 0:
			player->willBreak = true;
			break;
		case 1:
			voice->status.gate = 0;
			voice->status.volume = 0;
			break;
		}
		break;
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


uint8_t DefaultCharacters[][16] = {
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x18, 0x14, 0x04, 0x04, 0x0C, 0x10, 0x0C, 0x00, 0x00, 0x0C, 0x1C, 0x1C, 0x0C, 0x08, 0x0C},
	{0x00, 0x48, 0x12, 0x12, 0x12, 0x00, 0x00, 0x00, 0x00, 0x24, 0x7E, 0x36, 0x12, 0x00, 0x00, 0x00},
	{0x00, 0x24, 0x60, 0x1B, 0x12, 0x40, 0x1B, 0x12, 0x00, 0x00, 0x1E, 0x3F, 0x36, 0x3E, 0x3F, 0x12},
	{0x00, 0x08, 0x30, 0x27, 0x10, 0x21, 0x17, 0x04, 0x00, 0x00, 0x0E, 0x1F, 0x1E, 0x1F, 0x1F, 0x04},
	{0x00, 0x40, 0x11, 0x32, 0x04, 0x0C, 0x11, 0x23, 0x00, 0x22, 0x75, 0x3A, 0x14, 0x2A, 0x57, 0x23},
	{0x00, 0x10, 0x2A, 0x02, 0x10, 0x13, 0x00, 0x1D, 0x00, 0x0C, 0x1E, 0x3A, 0x7E, 0x77, 0x3A, 0x1D},
	{0x00, 0x10, 0x04, 0x0C, 0x18, 0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3C, 0x18, 0x00, 0x00, 0x00},
	{0x00, 0x08, 0x16, 0x0C, 0x08, 0x00, 0x00, 0x06, 0x00, 0x04, 0x0E, 0x3C, 0x38, 0x18, 0x0C, 0x06},
	{0x00, 0x30, 0x00, 0x00, 0x02, 0x06, 0x0C, 0x18, 0x00, 0x00, 0x18, 0x0C, 0x0E, 0x1E, 0x3C, 0x18},
	{0x00, 0x00, 0x20, 0x12, 0x40, 0x27, 0x08, 0x12, 0x00, 0x00, 0x04, 0x0A, 0x3E, 0x3F, 0x2C, 0x12},
	{0x00, 0x00, 0x18, 0x14, 0x40, 0x27, 0x04, 0x0C, 0x00, 0x00, 0x00, 0x0C, 0x3E, 0x3F, 0x1C, 0x0C},
	{0x00, 0x00, 0x00, 0x00, 0x10, 0x04, 0x0C, 0x18, 0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3C, 0x18},
	{0x00, 0x00, 0x00, 0x00, 0x60, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1E, 0x3F, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x04, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x0C},
	{0x00, 0x04, 0x0B, 0x06, 0x0C, 0x18, 0x30, 0x20, 0x00, 0x02, 0x07, 0x1E, 0x3C, 0x78, 0x70, 0x20},
	{0x00, 0x20, 0x58, 0x11, 0x01, 0x19, 0x03, 0x1E, 0x00, 0x1C, 0x3E, 0x7F, 0x77, 0x7F, 0x3F, 0x1E},
	{0x00, 0x10, 0x24, 0x04, 0x04, 0x04, 0x40, 0x3F, 0x00, 0x08, 0x1C, 0x1C, 0x1C, 0x1C, 0x3E, 0x3F},
	{0x00, 0x20, 0x58, 0x33, 0x06, 0x0C, 0x00, 0x3F, 0x00, 0x1C, 0x3E, 0x3F, 0x1E, 0x3C, 0x7E, 0x3F},
	{0x00, 0x20, 0x58, 0x33, 0x00, 0x41, 0x03, 0x1E, 0x00, 0x1C, 0x3E, 0x3F, 0x06, 0x27, 0x3F, 0x1E},
	{0x00, 0x66, 0x55, 0x01, 0x39, 0x01, 0x01, 0x03, 0x00, 0x00, 0x33, 0x7F, 0x3F, 0x07, 0x07, 0x03},
	{0x00, 0x60, 0x5F, 0x00, 0x38, 0x01, 0x43, 0x3E, 0x00, 0x1E, 0x3F, 0x7C, 0x3E, 0x07, 0x3F, 0x3E},
	{0x00, 0x10, 0x2E, 0x00, 0x18, 0x11, 0x03, 0x1E, 0x00, 0x0C, 0x1E, 0x7C, 0x7E, 0x77, 0x3F, 0x1E},
	{0x00, 0x60, 0x39, 0x03, 0x06, 0x0C, 0x08, 0x18, 0x00, 0x1E, 0x3F, 0x0F, 0x1E, 0x3C, 0x38, 0x18},
	{0x00, 0x20, 0x58, 0x03, 0x18, 0x11, 0x03, 0x1E, 0x00, 0x1C, 0x3E, 0x3F, 0x7E, 0x77, 0x3F, 0x1E},
	{0x00, 0x20, 0x58, 0x01, 0x19, 0x41, 0x03, 0x1E, 0x00, 0x1C, 0x3E, 0x3F, 0x1F, 0x27, 0x3F, 0x1E},
	{0x00, 0x00, 0x00, 0x10, 0x0C, 0x10, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x08, 0x0C, 0x08, 0x0C, 0x00},
	{0x00, 0x00, 0x00, 0x10, 0x0C, 0x10, 0x0C, 0x18, 0x00, 0x00, 0x00, 0x08, 0x0C, 0x08, 0x3C, 0x18},
	{0x00, 0x00, 0x08, 0x16, 0x0C, 0x00, 0x00, 0x06, 0x00, 0x00, 0x04, 0x0E, 0x3C, 0x18, 0x0C, 0x06},
	{0x00, 0x00, 0x00, 0x60, 0x3F, 0x40, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x1E, 0x3F, 0x3E, 0x3F, 0x00},
	{0x00, 0x00, 0x30, 0x00, 0x00, 0x06, 0x0C, 0x18, 0x00, 0x00, 0x00, 0x18, 0x0C, 0x1E, 0x3C, 0x18},
	{0x00, 0x20, 0x58, 0x33, 0x06, 0x0C, 0x10, 0x0C, 0x00, 0x1C, 0x3E, 0x3F, 0x1E, 0x0C, 0x08, 0x0C},
	{0x00, 0x20, 0x58, 0x19, 0x11, 0x17, 0x00, 0x1E, 0x00, 0x1C, 0x3E, 0x77, 0x7F, 0x77, 0x3C, 0x1E},
	{0x00, 0x10, 0x20, 0x18, 0x01, 0x19, 0x11, 0x33, 0x00, 0x08, 0x1C, 0x7E, 0x7F, 0x7F, 0x77, 0x33},
	{0x00, 0x60, 0x58, 0x03, 0x18, 0x11, 0x03, 0x3E, 0x00, 0x1C, 0x3E, 0x7F, 0x7E, 0x77, 0x7F, 0x3E},
	{0x00, 0x20, 0x58, 0x13, 0x10, 0x10, 0x03, 0x1E, 0x00, 0x1C, 0x3E, 0x73, 0x70, 0x76, 0x3F, 0x1E},
	{0x00, 0x60, 0x50, 0x10, 0x11, 0x13, 0x06, 0x3C, 0x00, 0x18, 0x3C, 0x76, 0x77, 0x7F, 0x7E, 0x3C},
	{0x00, 0x60, 0x5F, 0x00, 0x1C, 0x10, 0x00, 0x3F, 0x00, 0x1E, 0x3F, 0x78, 0x7C, 0x70, 0x7E, 0x3F},
	{0x00, 0x60, 0x5F, 0x00, 0x1C, 0x10, 0x10, 0x30, 0x00, 0x1E, 0x3F, 0x78, 0x7C, 0x70, 0x70, 0x30},
	{0x00, 0x20, 0x5E, 0x1C, 0x11, 0x11, 0x03, 0x1E, 0x00, 0x1C, 0x3E, 0x72, 0x77, 0x77, 0x3F, 0x1E},
	{0x00, 0x66, 0x55, 0x01, 0x19, 0x11, 0x11, 0x33, 0x00, 0x00, 0x33, 0x7F, 0x7F, 0x77, 0x77, 0x33},
	{0x00, 0x30, 0x06, 0x04, 0x04, 0x04, 0x00, 0x1E, 0x00, 0x0C, 0x1E, 0x1C, 0x1C, 0x1C, 0x3C, 0x1E},
	{0x00, 0x1C, 0x09, 0x01, 0x01, 0x41, 0x03, 0x1E, 0x00, 0x02, 0x0F, 0x07, 0x07, 0x27, 0x3F, 0x1E},
	{0x00, 0x64, 0x5B, 0x06, 0x04, 0x10, 0x10, 0x33, 0x00, 0x02, 0x37, 0x7E, 0x7C, 0x7C, 0x76, 0x33},
	{0x00, 0x60, 0x50, 0x10, 0x10, 0x10, 0x00, 0x3F, 0x00, 0x00, 0x30, 0x70, 0x70, 0x70, 0x7E, 0x3F},
	{0x00, 0x42, 0x45, 0x09, 0x01, 0x19, 0x11, 0x33, 0x00, 0x00, 0x23, 0x77, 0x7F, 0x7F, 0x77, 0x33},
	{0x00, 0x66, 0x45, 0x01, 0x11, 0x11, 0x11, 0x33, 0x00, 0x00, 0x33, 0x7F, 0x7F, 0x77, 0x77, 0x33},
	{0x00, 0x20, 0x58, 0x11, 0x11, 0x11, 0x03, 0x1E, 0x00, 0x1C, 0x3E, 0x77, 0x77, 0x77, 0x3F, 0x1E},
	{0x00, 0x60, 0x58, 0x03, 0x1E, 0x10, 0x10, 0x30, 0x00, 0x1C, 0x3E, 0x7F, 0x7E, 0x70, 0x70, 0x30},
	{0x00, 0x20, 0x58, 0x11, 0x11, 0x11, 0x00, 0x1F, 0x00, 0x1C, 0x3E, 0x77, 0x7B, 0x7D, 0x3E, 0x1F},
	{0x00, 0x60, 0x58, 0x03, 0x06, 0x10, 0x10, 0x33, 0x00, 0x1C, 0x3E, 0x7F, 0x7E, 0x7C, 0x76, 0x33},
	{0x00, 0x20, 0x5F, 0x00, 0x18, 0x01, 0x03, 0x3E, 0x00, 0x1E, 0x3F, 0x3C, 0x1E, 0x07, 0x7F, 0x3E},
	{0x00, 0x70, 0x27, 0x04, 0x04, 0x04, 0x04, 0x0C, 0x00, 0x0E, 0x3F, 0x1C, 0x1C, 0x1C, 0x1C, 0x0C},
	{0x00, 0x66, 0x55, 0x11, 0x11, 0x11, 0x03, 0x1E, 0x00, 0x00, 0x33, 0x77, 0x77, 0x77, 0x3F, 0x1E},
	{0x00, 0x66, 0x55, 0x11, 0x11, 0x03, 0x06, 0x0C, 0x00, 0x00, 0x33, 0x77, 0x77, 0x3F, 0x1E, 0x0C},
	{0x00, 0x66, 0x55, 0x15, 0x01, 0x19, 0x31, 0x21, 0x00, 0x00, 0x33, 0x6B, 0x7F, 0x7F, 0x73, 0x21},
	{0x00, 0x64, 0x0B, 0x06, 0x00, 0x18, 0x11, 0x33, 0x00, 0x02, 0x37, 0x1E, 0x3C, 0x7E, 0x77, 0x33},
	{0x00, 0x66, 0x55, 0x0B, 0x06, 0x04, 0x04, 0x0C, 0x00, 0x00, 0x33, 0x37, 0x1E, 0x1C, 0x1C, 0x0C},
	{0x00, 0x60, 0x33, 0x06, 0x0C, 0x58, 0x00, 0x3F, 0x00, 0x1E, 0x3F, 0x1E, 0x3C, 0x38, 0x7E, 0x3F},
	{0x00, 0x30, 0x2E, 0x08, 0x08, 0x08, 0x00, 0x1E, 0x00, 0x0C, 0x1E, 0x38, 0x38, 0x38, 0x3C, 0x1E},
	{0x00, 0x60, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00, 0x30, 0x18, 0x0C, 0x06, 0x03, 0x01},
	{0x00, 0x38, 0x12, 0x02, 0x02, 0x02, 0x02, 0x1E, 0x00, 0x04, 0x1E, 0x0E, 0x0E, 0x0E, 0x3E, 0x1E},
	{0x00, 0x10, 0x20, 0x18, 0x33, 0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x7E, 0x33, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1E, 0x3F},
};
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.



#define _USE_MATH_DEFINES
#ifndef __USE_MISC
#define __USE_MISC
#endif
#include <math.h>

#include <stdint.h>

static pcg32_random_t pcg;

void prtclib_setupPool(struct ParticlesLib *lib, int firstSprite, int poolCount, int particleAddr)
{
	lib->first_sprite_id = firstSprite;
	lib->pool_count = poolCount;
	lib->pool_next_id = 0;
	lib->particles_data_addr = particleAddr;

	for(int particle_id = 0; particle_id < lib->pool_count; ++particle_id)
	{
		int particle = lib->particles_data_addr + particle_id * PARTICLE_MEM_SIZE; // 6 bytes
		machine_poke_short(lib->core, particle + PARTICLE_MEM_LIFETIME, 0);
	}

	pcg32_srandom_r(&pcg, 20321911116532, (intptr_t)&pcg);
}

void prtclib_setupEmitter(struct ParticlesLib *lib, int emitterCount, int emitterAddr)
{
	lib->emitters_count = emitterCount;
	lib->emitters_data_addr = emitterAddr;
}

void prtclib_setSpawnerLabel(struct ParticlesLib *lib, int emitterId, struct Token *label)
{
	lib->emitters_label[emitterId] = label;
}

void prtclib_spawn(struct ParticlesLib *lib, int emitterId, float posX, float posY)
{
	if(emitterId < 0 && emitterId >= lib->emitters_count)
		return;

	int emitter = lib->emitters_data_addr + emitterId * EMITTER_MEM_SIZE; // 6 bytes

	machine_poke_short(lib->core, emitter + EMITTER_MEM_X, ((int16_t)posX * 16) & 0x1FFF);
	machine_poke_short(lib->core, emitter + EMITTER_MEM_Y, ((int16_t)posY * 16) & 0x1FFF);

	machine_poke(lib->core, emitter + EMITTER_MEM_DELAY, 0); // start with no delay

	uint8_t _appearance = dat_readU8(lib->emitters_label[emitterId], EMITTER_DATA_APPEARANCE, 0);
	float _shape = dat_readFloat(lib->emitters_label[emitterId], EMITTER_DATA_SHAPE, 1);
	float _outer = dat_readFloat(lib->emitters_label[emitterId], EMITTER_DATA_OUTER, 0);
	float _inner = dat_readFloat(lib->emitters_label[emitterId], EMITTER_DATA_INNER, 0);
	float _arc = dat_readFloat(lib->emitters_label[emitterId], EMITTER_DATA_ARC, 0);
	float _rotation = dat_readFloat(lib->emitters_label[emitterId], EMITTER_DATA_ROTATION, 0);
	float _speed_x = dat_readFloat(lib->emitters_label[emitterId], EMITTER_DATA_SPEED_X, 0);
	float _speed_y = dat_readFloat(lib->emitters_label[emitterId], EMITTER_DATA_SPEED_Y, 0);
	float _gravity = dat_readFloat(lib->emitters_label[emitterId], EMITTER_DATA_GRAVITY, 0);
	uint8_t _count = dat_readU8(lib->emitters_label[emitterId], EMITTER_DATA_COUNT, 0);
	uint8_t _delay = dat_readU8(lib->emitters_label[emitterId], EMITTER_DATA_DELAY, 0);

	uint8_t repeat = 1 + dat_readU8(lib->emitters_label[emitterId], EMITTER_DATA_REPEAT, 0);
	machine_poke(lib->core, emitter + EMITTER_MEM_REPEAT, repeat);
}

void prtclib_stop(struct ParticlesLib *lib, int emitterId)
{
	if(emitterId < 0 && emitterId >= lib->emitters_count)
		return;

	int emitter = lib->emitters_data_addr + emitterId * EMITTER_MEM_SIZE; // 6 bytes

	machine_poke(lib->core, emitter + EMITTER_MEM_REPEAT, 0);
}

void prtclib_update(struct Core *core, struct ParticlesLib *lib)
{
	struct Interpreter *interpreter = core->interpreter;

	struct Token *dataToken;
	enum ErrorCode errorCode;

	// update emitters
	for(int emitter_id = 0; emitter_id < lib->emitters_count; ++emitter_id)
	{
		int emitter = lib->emitters_data_addr + emitter_id * EMITTER_MEM_SIZE; // 6 bytes

		float emitter_pos_x = (float)machine_peek_short(lib->core, emitter + EMITTER_MEM_X, &errorCode) / 16;
		float emitter_pos_y = (float)machine_peek_short(lib->core, emitter + EMITTER_MEM_Y, &errorCode) / 16;

		// TODO: must return error at some point

		// wait for delay to end
		int delay = machine_peek(lib->core, emitter + EMITTER_MEM_DELAY);
		if(delay > 0)
		{
			machine_poke(lib->core, emitter + EMITTER_MEM_DELAY, delay - 1);
			continue;
		}

		// is there more to repeat?
		int repeat = machine_peek(lib->core, emitter + EMITTER_MEM_REPEAT);
		if(repeat > 0)
		{
			float shape = dat_readFloat(lib->emitters_label[emitter_id], EMITTER_DATA_SHAPE, 1);
			float outer = dat_readFloat(lib->emitters_label[emitter_id], EMITTER_DATA_OUTER, 0);
			float inner = dat_readFloat(lib->emitters_label[emitter_id], EMITTER_DATA_INNER, 0);
			float arc = dat_readFloat(lib->emitters_label[emitter_id], EMITTER_DATA_ARC, 0);
			float rotation = dat_readFloat(lib->emitters_label[emitter_id], EMITTER_DATA_ROTATION, 0);
			float speed_x = dat_readFloat(lib->emitters_label[emitter_id], EMITTER_DATA_SPEED_X, 0);
			float speed_y = dat_readFloat(lib->emitters_label[emitter_id], EMITTER_DATA_SPEED_Y, 0);
			float gravity = dat_readFloat(lib->emitters_label[emitter_id], EMITTER_DATA_GRAVITY, 0);
			uint8_t count = dat_readU8(lib->emitters_label[emitter_id], EMITTER_DATA_COUNT, 0);
			uint8_t delay = dat_readU8(lib->emitters_label[emitter_id], EMITTER_DATA_DELAY, 0);

			// reduce repeat
			machine_poke(lib->core, emitter + EMITTER_MEM_REPEAT, repeat - 1);

			// reset delay
			machine_poke(lib->core, emitter + EMITTER_MEM_DELAY, delay);

			for(int i = 0; i < count; ++i)
			{
				// spawn a particle
				int particle_id = lib->pool_next_id;
				lib->pool_next_id = (lib->pool_next_id + 1) % lib->pool_count;

				int particle = lib->particles_data_addr + particle_id * PARTICLE_MEM_SIZE; // 6 bytes

				int sprite_id = lib->first_sprite_id + particle_id;
				struct Sprite *spr = &lib->core->machine->spriteRegisters.sprites[sprite_id];

				float sprite_distance_x;
				float sprite_distance_y;
				int sign;

				// inner, outer ring
				if(outer > 0 && outer > inner && shape != 0)
				{
					if(shape > 0)
					{
						float angle = (float)ldexp(pcg32_random_r(&pcg), -32);
						float r = (float)sqrt(ldexp(pcg32_random_r(&pcg), -32));
						float diff = outer - inner;
						float space_x = r * (diff) + inner;
						float space_y = r * (diff) + inner;
						sprite_distance_x = cosf(angle * M_PI * 2) * space_x;
						sprite_distance_y = sinf(angle * M_PI * 2) * space_y * shape;
					}
					else if(inner == 0)
					{
						sign = pcg32_boundedrand_r(&pcg, 2) * 2 - 1;
						sprite_distance_x = (float)pcg32_boundedrand_r(&pcg, outer) * sign;
						sign = pcg32_boundedrand_r(&pcg, 2) * 2 - 1;
						sprite_distance_y = (float)pcg32_boundedrand_r(&pcg, outer) * sign * -shape;
					}
					else
					{
						float x, y;
						int sign;
						float spectral = outer + outer * -shape;
						double choose = ldexp(pcg32_random_r(&pcg), -32) * spectral;
						if(choose < outer)
						{
							// horizontal
							sign = pcg32_boundedrand_r(&pcg, 2) * 2 - 1;
							sprite_distance_x = (float)pcg32_boundedrand_r(&pcg, outer * 2) - outer;
							sprite_distance_y =
								((float)pcg32_boundedrand_r(&pcg, outer - inner) + inner) * sign * -shape;
						}
						else
						{
							// vertical
							sign = pcg32_boundedrand_r(&pcg, 2) * 2 - 1;
							sprite_distance_x = ((float)pcg32_boundedrand_r(&pcg, outer - inner) + inner) * sign;
							sprite_distance_y = ((float)pcg32_boundedrand_r(&pcg, outer * 2) - outer) * -shape;
						}
					}
				}
				else
				{
					sprite_distance_x = 0;
					sprite_distance_y = 0;
				}

				if(gravity > 0)
				{
					int a = 0;
				}

				float vector_len = sqrtf(sprite_distance_x * sprite_distance_x + sprite_distance_y * sprite_distance_y);
				float sprite_norm_x = sprite_distance_x / vector_len;
				float sprite_norm_y = sprite_distance_y / vector_len;

				// position
				spr->x = (int)((emitter_pos_x + sprite_distance_x + SPRITE_OFFSET_X) * 16) & 0x1FFF;
				spr->y = (int)((emitter_pos_y + sprite_distance_y + SPRITE_OFFSET_Y) * 16) & 0x1FFF;

				// speed x,y
				machine_poke_short(lib->core, particle + PARTICLE_MEM_X, speed_x + sprite_norm_x * gravity);
				machine_poke_short(lib->core, particle + PARTICLE_MEM_Y, speed_y + sprite_norm_y * gravity);

				// lifetime
				machine_poke_short(lib->core, particle + PARTICLE_MEM_LIFETIME, 0);
			}
		}
	}

	// update particles
	for(int particle_id = 0; particle_id < lib->pool_count; ++particle_id)
	{
		int particle = lib->particles_data_addr + particle_id * PARTICLE_MEM_SIZE; // 6 bytes

		// sprite
		int sprite_id = lib->first_sprite_id + particle_id;
		struct Sprite *spr = &lib->core->machine->spriteRegisters.sprites[sprite_id];

		// position x
		float speed_x = (float)machine_peek_short(lib->core, particle + PARTICLE_MEM_X, &errorCode);
		spr->x = (int)(spr->x + speed_x) & 0x1FFF;

		// position y
		float speed_y = (float)machine_peek_short(lib->core, particle + PARTICLE_MEM_Y, &errorCode);
		spr->y = (int)(spr->y + speed_y) & 0x1FFF;
	}
}

void prtclib_interrupt(struct Core *core, struct ParticlesLib *lib)
{
	enum ErrorCode errorCode;

	for(int particle_id = 0; particle_id < lib->pool_count; ++particle_id)
	{
		int particle = lib->particles_data_addr + particle_id * PARTICLE_MEM_SIZE; // 6 bytes

		// lifetime
		int life_time = machine_peek_short(lib->core, particle + PARTICLE_MEM_LIFETIME, &errorCode);
		machine_poke_short(lib->core, particle + PARTICLE_MEM_LIFETIME, (life_time + 1) & 0x1FFF);

		lib->interrupt_sprite_id = lib->first_sprite_id + particle_id;
		lib->interrupt_particle_addr = lib->particles_data_addr + particle_id * PARTICLE_MEM_SIZE;

		itp_runInterrupt(core, InterruptTypeParticle);
	}

	for(int emitter_id = 0; emitter_id < lib->emitters_count; ++emitter_id)
	{
		int emitter = lib->emitters_data_addr + emitter_id * EMITTER_MEM_SIZE; // 6 bytes

		int repeat = machine_peek(lib->core, emitter + EMITTER_MEM_REPEAT);
		if(repeat > 0)
		{
			uint8_t count = dat_readU8(lib->emitters_label[emitter_id], EMITTER_DATA_COUNT, 0);
			if(count > 0)
			{
				lib->interrupt_emitter_id = emitter_id;
				lib->interrupt_emitter_addr = emitter;
				itp_runInterrupt(core, InterruptTypeEmitter);
			}
		}
	}
}

void prtclib_clear(struct Core *core, struct ParticlesLib *lib)
{
	for(int particle_id = 0; particle_id < lib->pool_count; ++particle_id)
	{
		int particle = lib->particles_data_addr + particle_id * PARTICLE_MEM_SIZE; // 6 bytes
		machine_poke_short(lib->core, particle + PARTICLE_MEM_LIFETIME, 0);

		int sprite_id = lib->first_sprite_id + particle_id;
		struct Sprite *spr = &lib->core->machine->spriteRegisters.sprites[sprite_id];

		spr->x = 0;
		spr->y = 0;
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdint.h>

bool sprlib_isSpriteOnScreen(struct Sprite *sprite)
{
	int size = (sprite->attr.size + 1) << 3;
	return ((sprite->x / 16) < SCREEN_WIDTH + SPRITE_OFFSET_X && (sprite->y / 16) < SCREEN_HEIGHT + SPRITE_OFFSET_Y &&
		(sprite->x / 16) + size > SPRITE_OFFSET_X && (sprite->y / 16) + size > SPRITE_OFFSET_Y);
}

bool sprlib_checkSingleCollision(struct SpritesLib *lib, struct Sprite *sprite, struct Sprite *otherSprite)
{
	if(sprlib_isSpriteOnScreen(otherSprite))
	{
		int ax1 = (sprite->x / 16);
		int ay1 = (sprite->y / 16);

		int ax2 = (otherSprite->x / 16);
		int ay2 = (otherSprite->y / 16);

		int s1 = (sprite->attr.size + 1) << 3;
		int s2 = (otherSprite->attr.size + 1) << 3;

		int bx1 = ax1 + s1;
		int by1 = ay1 + s1;
		int bx2 = ax2 + s2;
		int by2 = ay2 + s2;

		// rectangle check
		if(bx1 > ax2 && by1 > ay2 && ax1 < bx2 && ay1 < by2)
		{
			// pixel exact check
			int diffX = ax2 - ax1;
			int diffY = ay2 - ay1;

			struct Character *characters = lib->core->machine->videoRam.characters;
			int c1 = sprite->character;
			int c2 = otherSprite->character;

			for(int line = 0; line < s1; line++)
			{
				if(line - diffY >= 0 && line - diffY < s2)
				{
					int line1 = sprite->attr.flipY ? (s1 - line - 1) : line;
					int line2 = otherSprite->attr.flipY ? (s2 - (line - diffY) - 1) : (line - diffY);
					bool flx1 = sprite->attr.flipX;
					bool flx2 = otherSprite->attr.flipX;

					uint32_t source1 = 0;
					int chLine1 = line1 & 7;
					int rc1 = c1 + (line1 >> 3 << 4);
					for(int i = 0; i <= sprite->attr.size; i++)
					{
						uint8_t *data = characters[flx1 ? (rc1 + sprite->attr.size - i) : (rc1 + i)].data;
						uint32_t val = (data[chLine1] | data[chLine1 + 8]);
						if(flx1)
						{
							// reverse bits
							val =
								(((val * 0x0802LU & 0x22110LU) | (val * 0x8020LU & 0x88440LU)) * 0x10101LU >> 16) & 0xFF;
						}
						source1 |= val << (24 - (i << 3));
					}

					uint32_t source2 = 0;
					int chLine2 = line2 & 7;
					int rc2 = c2 + (line2 >> 3 << 4);
					for(int i = 0; i <= otherSprite->attr.size; i++)
					{
						uint8_t *data = characters[flx2 ? (rc2 + otherSprite->attr.size - i) : (rc2 + i)].data;
						uint32_t val = (data[chLine2] | data[chLine2 + 8]);
						if(flx2)
						{
							// reverse bits
							val =
								(((val * 0x0802LU & 0x22110LU) | (val * 0x8020LU & 0x88440LU)) * 0x10101LU >> 16) & 0xFF;
						}

						int shift = (24 - (i << 3) - diffX);
						if(shift >= 0 && shift < 32)
						{
							source2 |= val << shift;
						}
						else if(shift > -32 && shift < 0)
						{
							source2 |= val >> -shift;
						}
					}

					if(source1 & source2)
					{
						return true;
					}
				}
			}
		}
	}
	return false;
}

bool sprlib_checkCollision(struct SpritesLib *lib, int checkIndex, int firstIndex, int lastIndex)
{
	struct Sprite *sprites = lib->core->machine->spriteRegisters.sprites;
	struct Sprite *sprite = &sprites[checkIndex];

	if(sprlib_isSpriteOnScreen(sprite))
	{
		for(int i = firstIndex; i <= lastIndex; i++)
		{
			if(i != checkIndex)
			{
				if(sprlib_checkSingleCollision(lib, sprite, &sprites[i]))
				{
					lib->lastHit = i;
					return true;
				}
			}
		}
	}
	return false;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdint.h>
#include <string.h>

#define FONT_CHAR_OFFSET 192

extern uint32_t better_palette[];

void runStartupSequence(struct Core *core)
{
	struct DataEntry *entries = core->interpreter->romDataManager.entries;

	// init font and window
	struct TextLib *textLib = &core->interpreter->textLib;
	textLib->fontCharOffset = FONT_CHAR_OFFSET;
	txtlib_clearScreen(textLib);

	// TODO: should setup overlay window here

	// default characters/font
	if(strcmp(entries[0].comment, "FONT") == 0)
	{
		memcpy(&core->machine->videoRam.characters[FONT_CHAR_OFFSET],
			&core->machine->cartridgeRom[entries[0].start],
			entries[0].length);
	}

	// default palettes
	uint8_t *colors = core->machine->colorRegisters.colors;

	colors[0] = 2;
	colors[1] = 5;
	colors[2] = 7;
	colors[3] = 3;

	colors[4] = 2;
	colors[5] = 61;
	colors[6] = 62;
	colors[7] = 3;

	colors[8] = 2;
	colors[9] = 18;
	colors[10] = 19;
	colors[11] = 3;

	colors[12] = 2;
	colors[13] = 35;
	colors[14] = 34;
	colors[15] = 3;

	colors[16] = 2;
	colors[17] = 53;
	colors[18] = 54;
	colors[19] = 3;

	colors[20] = 2;
	colors[21] = 13;
	colors[22] = 14;
	colors[23] = 3;

	colors[24] = 2;
	colors[25] = 45;
	colors[26] = 46;
	colors[27] = 3;

	colors[28] = 2;
	colors[29] = 26;
	colors[30] = 27;
	colors[31] = 3;

	// main palettes
	int palLen = entries[1].length;
	if(palLen > 32)
		palLen = 32;
	memcpy(core->machine->colorRegisters.colors, &core->machine->cartridgeRom[entries[1].start], palLen);

	// main characters
	memcpy(core->machine->videoRam.characters, &core->machine->cartridgeRom[entries[2].start], entries[2].length);

	// main background source
	int bgStart = entries[3].start;
	core->interpreter->textLib.sourceAddress = 0x10000 + bgStart + 4;
	core->interpreter->textLib.sourceWidth = core->machine->cartridgeRom[bgStart + 2];
	core->interpreter->textLib.sourceHeight = core->machine->cartridgeRom[bgStart + 3];

	// voices
	for(int i = 0; i < NUM_VOICES; i++)
	{
		struct Voice *voice = &core->machine->audioRegisters.voices[i];
		voice->attr.pulseWidth = 7;
		voice->status.volume = 15;
		voice->status.mix = 3;
		voice->envS = 15;
	}

	// main sound source
	core->interpreter->audioLib.sourceAddress = 0x10000 + entries[15].start;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>
#include <string.h>

extern bool fake_shown, fake_safe;
extern int fake_width, fake_height, fake_left, fake_right, fake_top, fake_bottom;

struct Plane *txtlib_getBackground(struct TextLib *lib, int bg)
{
	switch(bg)
	{
	case 0:
		return &lib->core->machine->videoRam.planeA;

	case 1:
		return &lib->core->machine->videoRam.planeB;

	case 2:
		return &lib->core->machine->videoRam.planeC;

	case 3:
		return &lib->core->machine->videoRam.planeD;

	case OVERLAY_BG:
		return &lib->core->overlay->plane;

	default:
		assert(0);
		return NULL;
	}
}

void txtlib_setCellAt(struct Plane *plane, int x, int y, int character, union CharacterAttributes attr)
{
	struct Cell *cell = &plane->cells[y & ROWS_MASK][x & COLS_MASK];
	if(character >= 0)
	{
		cell->character = character;
	}
	cell->attr = attr;
}

void txtlib_scrollRow(struct Plane *plane, int fromX, int toX, int y, int deltaX, int deltaY)
{
	if(deltaX > 0)
	{
		for(int x = toX; x > fromX; x--)
		{
			plane->cells[y][x] = plane->cells[(y - deltaY) & ROWS_MASK][(x - deltaX) & COLS_MASK];
		}
	}
	else if(deltaX < 0)
	{
		for(int x = fromX; x < toX; x++)
		{
			plane->cells[y][x] = plane->cells[(y - deltaY) & ROWS_MASK][(x - deltaX) & COLS_MASK];
		}
	}
	else
	{
		for(int x = fromX; x <= toX; x++)
		{
			plane->cells[y][x] = plane->cells[(y - deltaY) & ROWS_MASK][(x - deltaX) & COLS_MASK];
		}
	}
}

void txtlib_scroll(struct Plane *plane, int fromX, int fromY, int toX, int toY, int deltaX, int deltaY)
{
	if(deltaY > 0)
	{
		for(int y = toY; y > fromY; y--)
		{
			txtlib_scrollRow(plane, fromX, toX, y, deltaX, deltaY);
		}
	}
	else if(deltaY < 0)
	{
		for(int y = fromY; y < toY; y++)
		{
			txtlib_scrollRow(plane, fromX, toX, y, deltaX, deltaY);
		}
	}
	else
	{
		for(int y = fromY; y <= toY; y++)
		{
			txtlib_scrollRow(plane, fromX, toX, y, deltaX, deltaY);
		}
	}
}

void txtlib_scrollWindowIfNeeded(struct TextLib *lib)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->windowBg);

	if(lib->cursorY >= lib->windowHeight)
	{
		// scroll
		txtlib_scroll(plane,
			lib->windowX,
			lib->windowY,
			lib->windowX + lib->windowWidth - 1,
			lib->windowY + lib->windowHeight - 1,
			0,
			-1);

		// clear bottom line
		int py = lib->windowY + lib->windowHeight - 1;
		for(int x = 0; x < lib->windowWidth; x++)
		{
			int px = x + lib->windowX;
			txtlib_setCellAt(plane, px, py, lib->fontCharOffset, lib->charAttr); // space
		}

		lib->cursorY = lib->windowHeight - 1;

		struct Interpreter *interpreter = lib->core->interpreter;
		if(interpreter->state == StateEvaluate && lib->windowBg != OVERLAY_BG)
		{
			interpreter->waitCount = 1;
			interpreter->exitEvaluation = true;
			interpreter->cycles += lib->windowWidth * lib->windowHeight * 2;
		}
	}
}

void txtlib_printText(struct TextLib *lib, const char *text)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->windowBg);
	const char *letter = text;
	size_t word_len;
	bool auto_newline = false;
count_word_len:
	word_len = 0;
	while(letter[word_len] && letter[word_len] != ' ' && letter[word_len] != '\n')
		word_len++;
	if(word_len > 0 && lib->cursorX > 0 && lib->cursorX + word_len > lib->windowWidth) // && !auto_newline)
	{
		lib->cursorX = 0;
		lib->cursorY++;
	}
	while(*letter)
	{
		if(*letter == ' ' && lib->cursorX == 0 && auto_newline)
		{
			letter++;
			auto_newline = false;
			goto count_word_len;
		}

		txtlib_scrollWindowIfNeeded(lib);

		if(*letter >= 32)
		{
			char printableLetter = *letter;
			if(printableLetter >= 'a' && printableLetter <= 'z')
			{
				printableLetter -= 32;
			}
			txtlib_setCellAt(plane,
				lib->cursorX + lib->windowX,
				lib->cursorY + lib->windowY,
				lib->fontCharOffset + (printableLetter - 32),
				lib->charAttr);
			if(lib->windowBg != OVERLAY_BG)
			{
				lib->core->interpreter->cycles += 2;
			}
			lib->cursorX++;
		}
		else if(*letter == '\n')
		{
			lib->cursorX = 0;
			lib->cursorY++;
		}

		if(lib->cursorX >= lib->windowWidth)
		{
			lib->cursorX = 0;
			lib->cursorY++;
			auto_newline = true;
		}

		if(*letter == ' ')
		{
			letter++;
			goto count_word_len;
		}
		letter++;
	}
}

bool txtlib_deleteBackward(struct TextLib *lib)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->windowBg);

	// clear cursor
	txtlib_setCellAt(
		plane, lib->cursorX + lib->windowX, lib->cursorY + lib->windowY, lib->fontCharOffset, lib->charAttr);

	// move back cursor
	if(lib->cursorX > 0)
	{
		lib->cursorX--;
	}
	else if(lib->cursorY > 0)
	{
		lib->cursorX = lib->windowX + lib->windowWidth - 1;
		lib->cursorY--;
	}
	else
	{
		return false;
	}

	// clear cell
	txtlib_setCellAt(
		plane, lib->cursorX + lib->windowX, lib->cursorY + lib->windowY, lib->fontCharOffset, lib->charAttr);

	lib->core->interpreter->cycles += 4;
	return true;
}

void txtlib_writeText(struct TextLib *lib, const char *text, int x, int y)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->bg);
	const char *letter = text;
	while(*letter)
	{
		if(*letter >= 32)
		{
			char printableLetter = *letter;
			if(printableLetter >= 'a' && printableLetter <= 'z')
			{
				printableLetter -= 32;
			}
			txtlib_setCellAt(plane, x, y, lib->fontCharOffset + (printableLetter - 32), lib->charAttr);
			if(lib->windowBg != OVERLAY_BG)
			{
				lib->core->interpreter->cycles += 2;
			}
			x++;
		}
		letter++;
	}
}

void txtlib_writeNumber(struct TextLib *lib, int number, int digits, int x, int y)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->bg);

	if(number < 0)
	{
		// negative number
		number *= -1;
		txtlib_setCellAt(plane, x, y, lib->fontCharOffset + 13, lib->charAttr); // "-"
		x += digits;
		digits--;
	}
	else
	{
		x += digits;
	}

	int div = 1;
	for(int i = 0; i < digits; i++)
	{
		x--;
		txtlib_setCellAt(plane, x, y, lib->fontCharOffset + ((number / div) % 10 + 16), lib->charAttr);
		div *= 10;
	}

	if(lib->windowBg != OVERLAY_BG)
	{
		lib->core->interpreter->cycles += digits * 2;
	}
}

void txtlib_inputBegin(struct TextLib *lib)
{
	lib->inputBuffer[0] = 0;
	lib->inputLength = 0;
	lib->blink = 0;
	lib->core->machine->ioRegisters.key = 0;

	lib->core->machine->ioRegisters.status.keyboardVisible = 1;
	delegate_controlsDidChange(lib->core);

	txtlib_scrollWindowIfNeeded(lib);
}

bool txtlib_inputUpdate(struct TextLib *lib)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->windowBg);

	char key = lib->core->machine->ioRegisters.key;
	bool done = false;
	if(key)
	{
		if(key == CoreInputKeyBackspace)
		{
			if(lib->inputLength > 0)
			{
				if(txtlib_deleteBackward(lib))
				{
					lib->inputBuffer[--lib->inputLength] = 0;
				}
			}
		}
		else if(key == CoreInputKeyReturn)
		{
			// clear cursor
			txtlib_setCellAt(
				plane, lib->cursorX + lib->windowX, lib->cursorY + lib->windowY, lib->fontCharOffset, lib->charAttr);
			txtlib_printText(lib, "\n");
			done = true;
		}
		else if(key >= 32)
		{
			if(lib->inputLength < INPUT_BUFFER_SIZE - 2)
			{
				char text[2] = {key, 0};
				txtlib_printText(lib, text);
				lib->inputBuffer[lib->inputLength++] = key;
				lib->inputBuffer[lib->inputLength] = 0;

				txtlib_scrollWindowIfNeeded(lib);
			}
		}
		lib->blink = 0;
		lib->core->machine->ioRegisters.key = 0;
	}
	if(!done)
	{
		txtlib_setCellAt(plane,
			lib->cursorX + lib->windowX,
			lib->cursorY + lib->windowY,
			lib->fontCharOffset + (lib->blink++ < 30 ? 63 : 0),
			lib->charAttr);
		if(lib->blink == 60)
		{
			lib->blink = 0;
		}
	}
	return done;
}

void txtlib_clearWindow(struct TextLib *lib)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->windowBg);

	lib->cursorX = 0;
	lib->cursorY = 0;
	for(int y = 0; y < lib->windowHeight; y++)
	{
		int py = y + lib->windowY;
		for(int x = 0; x < lib->windowWidth; x++)
		{
			int px = x + lib->windowX;
			txtlib_setCellAt(plane, px, py, lib->fontCharOffset, lib->charAttr);
		}
	}
	lib->core->interpreter->cycles += lib->windowWidth * lib->windowHeight * 2;
}

void txtlib_resetWindow(struct TextLib *lib)
{
	struct Core *core = lib->core;
	struct IORegisters *io = &core->machine->ioRegisters;

	int left = fake_safe ? fake_left : io->safe.left;
	int right = fake_safe ? fake_right : io->safe.right;
	int top = fake_safe ? fake_top : io->safe.top;
	int bottom = fake_safe ? fake_bottom : io->safe.bottom;
	int width = fake_shown ? fake_width : (io->shown.width ? io->shown.width : SCREEN_WIDTH);
	int height = fake_shown ? fake_height : (io->shown.height ? io->shown.height : SCREEN_HEIGHT);

	lib->windowX = (left + 7) / 8;
	lib->windowY = (top + 7) / 8;
	lib->windowWidth = width / 8 - (left + 7) / 8 - (right + 7) / 8;
	lib->windowHeight = height / 8 - (top + 7) / 8 - (bottom + 7) / 8;
	lib->cursorX = 0;
	lib->cursorY = 0;
	lib->bg = 0;
}

void txtlib_clearScreen(struct TextLib *lib)
{
	struct VideoRegisters *reg = &lib->core->machine->videoRegisters;

	memset(&lib->core->machine->videoRam.planeA, 0, sizeof(struct Plane));
	memset(&lib->core->machine->videoRam.planeB, 0, sizeof(struct Plane));
	memset(&lib->core->machine->videoRam.planeC, 0, sizeof(struct Plane));
	memset(&lib->core->machine->videoRam.planeD, 0, sizeof(struct Plane));

	reg->scrollAX = 0;
	reg->scrollAY = 0;
	reg->scrollBX = 0;
	reg->scrollBY = 0;
	reg->scrollCX = 0;
	reg->scrollCY = 0;
	reg->scrollDX = 0;
	reg->scrollDY = 0;
	reg->attr.spritesEnabled = 1;
	reg->attr.planeAEnabled = 1;
	reg->attr.planeBEnabled = 1;
	reg->attr.planeCEnabled = 1;
	reg->attr.planeDEnabled = 1;

	txtlib_resetWindow(lib);

	lib->core->interpreter->cycles += PLANE_COLUMNS * PLANE_ROWS * 2 * 2;
}

void txtlib_clearBackground(struct TextLib *lib, int bg)
{
	struct Plane *plane = txtlib_getBackground(lib, bg);
	memset(plane, 0, sizeof(struct Plane));
	lib->core->interpreter->cycles += PLANE_COLUMNS * PLANE_ROWS * 2;
}

struct Cell *txtlib_getCell(struct TextLib *lib, int x, int y)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->bg);
	return &plane->cells[y & ROWS_MASK][x & COLS_MASK];
}

void txtlib_setCell(struct TextLib *lib, int x, int y, int character)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->bg);
	txtlib_setCellAt(plane, x, y, character, lib->charAttr);
}

void txtlib_setCells(struct TextLib *lib, int fromX, int fromY, int toX, int toY, int character)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->bg);
	for(int y = fromY; y <= toY; y++)
	{
		for(int x = fromX; x <= toX; x++)
		{
			txtlib_setCellAt(plane, x, y, character, lib->charAttr);
		}
	}
	lib->core->interpreter->cycles += (toX - fromX + 1) * (toY - fromY + 1) * 2;
}

void txtlib_setCellsAttr(struct TextLib *lib, int fromX, int fromY, int toX, int toY, int pal, int flipX, int flipY, int prio)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->bg);
	for(int y = fromY; y <= toY; y++)
	{
		for(int x = fromX; x <= toX; x++)
		{
			struct Cell *cell = &plane->cells[y & ROWS_MASK][x & COLS_MASK];
			if(pal >= 0)
				cell->attr.palette = pal;
			if(flipX >= 0)
				cell->attr.flipX = flipX;
			if(flipY >= 0)
				cell->attr.flipY = flipY;
			if(prio >= 0)
				cell->attr.priority = prio;
		}
	}
	lib->core->interpreter->cycles += (toX - fromX + 1) * (toY - fromY + 1) * 2;
}

void txtlib_scrollBackground(struct TextLib *lib, int fromX, int fromY, int toX, int toY, int deltaX, int deltaY)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->bg);
	txtlib_scroll(plane, fromX, fromY, toX, toY, deltaX, deltaY);
	lib->core->interpreter->cycles += (toX - fromX + 1) * (toY - fromY + 1) * 2;
}

void txtlib_copyBackground(struct TextLib *lib, int srcX, int srcY, int width, int height, int dstX, int dstY)
{
	struct Plane *plane = txtlib_getBackground(lib, lib->bg);

	for(int y = 0; y < height; y++)
	{
		int py = dstY + y;
		int addr = lib->sourceAddress + ((srcY + y) * lib->sourceWidth + srcX) * 2;
		for(int x = 0; x < width; x++)
		{
			int px = dstX + x;
			struct Cell *cell = &plane->cells[py & ROWS_MASK][px & COLS_MASK];
			cell->character = machine_peek(lib->core, addr++);
			cell->attr.value = machine_peek(lib->core, addr++);
		}
	}
	lib->core->interpreter->cycles += width * height * 2;
}

int txtlib_getSourceCell(struct TextLib *lib, int x, int y, bool getAttrs)
{
	if(x >= 0 && y >= 0 && x < lib->sourceWidth && y < lib->sourceHeight)
	{
		int address = lib->sourceAddress + ((y * lib->sourceWidth) + x) * 2;
		if(getAttrs)
		{
			return machine_peek(lib->core, address + 1);
		}
		else
		{
			return machine_peek(lib->core, address);
		}
	}
	return -1;
}

bool txtlib_setSourceCell(struct TextLib *lib, int x, int y, int character)
{
	int address = lib->sourceAddress + ((y * lib->sourceWidth) + x) * 2;
	// only working RAM is allowed
	if(address < 0x9000 || address + 1 >= 0xE000)
	{
		return false;
	}

	if(character >= 0)
	{
		machine_poke(lib->core, address, character);
	}
	machine_poke(lib->core, address + 1, lib->charAttr.value);
	return true;
}

void txtlib_itobin(char *buffer, size_t buffersize, size_t width, int value)
{
	if(width < 1)
	{
		width = 1;
	}
	unsigned int mask = 1 << 15;
	int p = 0;
	bool active = false;
	while(mask && p < buffersize - 1)
	{
		if(active || (value & mask) || mask < (1 << width))
		{
			buffer[p++] = (value & mask) ? '1' : '0';
			active = true;
		}
		mask = (mask >> 1) & 0x7FFF;
	}
	buffer[p] = 0;
}
/*
 * Copyright (c) 2020 rxi
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */


#define MAX_CALLBACKS 32

typedef struct
{
	log_LogFn fn;
	void *udata;
	int level;
} Callback;

static struct
{
	void *udata;
	log_LockFn lock;
	int level;
	bool quiet;
	Callback callbacks[MAX_CALLBACKS];
} L;

static const char *level_strings[] = {"TRC", "DBG", "NFO", "WRN", "ERR", "FTL"};

#ifdef LOG_USE_COLOR
static const char *level_colors[] = {"\x1b[94m", "\x1b[36m", "\x1b[32m", "\x1b[33m", "\x1b[31m", "\x1b[35m"};
#endif

static void stdout_callback(log_Event *ev)
{
	char buf[16];
	buf[strftime(buf, sizeof(buf), "%H:%M:%S", ev->time)] = '\0';
#ifdef LOG_USE_COLOR
	fprintf(ev->udata,
		"%s %s%-3s\x1b[0m \x1b[90m%s:%d:\x1b[0m ",
		buf,
		level_colors[ev->level],
		level_strings[ev->level],
		ev->file,
		ev->line);
#else
	fprintf(ev->udata, "%s %-5s %s:%d: ", buf, level_strings[ev->level], ev->file, ev->line);
#endif
	vfprintf(ev->udata, ev->fmt, ev->ap);
	fprintf(ev->udata, "\n");
	fflush(ev->udata);
}

static void file_callback(log_Event *ev)
{
	char buf[64];
	buf[strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", ev->time)] = '\0';
	fprintf(ev->udata, "%s %-5s %s:%d: ", buf, level_strings[ev->level], ev->file, ev->line);
	vfprintf(ev->udata, ev->fmt, ev->ap);
	fprintf(ev->udata, "\n");
	fflush(ev->udata);
}

static void lock(void)
{
	if(L.lock)
	{
		L.lock(true, L.udata);
	}
}

static void unlock(void)
{
	if(L.lock)
	{
		L.lock(false, L.udata);
	}
}

const char *log_level_string(int level)
{
	return level_strings[level];
}

void log_set_lock(log_LockFn fn, void *udata)
{
	L.lock = fn;
	L.udata = udata;
}

void log_set_level(int level)
{
	L.level = level;
}

void log_set_quiet(bool enable)
{
	L.quiet = enable;
}

int log_add_callback(log_LogFn fn, void *udata, int level)
{
	for(int i = 0; i < MAX_CALLBACKS; i++)
	{
		if(!L.callbacks[i].fn)
		{
			L.callbacks[i] = (Callback){fn, udata, level};
			return 0;
		}
	}
	return -1;
}

int log_add_fp(FILE *fp, int level)
{
	return log_add_callback(file_callback, fp, level);
}

static void init_event(log_Event *ev, void *udata)
{
	if(!ev->time)
	{
		time_t t = time(NULL);
		ev->time = localtime(&t);
	}
	ev->udata = udata;
}

void log_log(int level, const char *file, int line, const char *fmt, ...)
{
	log_Event ev = {
		.fmt = fmt,
		.file = file,
		.line = line,
		.level = level,
	};

	lock();

	if(!L.quiet && level >= L.level)
	{
		init_event(&ev, stderr);
		va_start(ev.ap, fmt);
		stdout_callback(&ev);
		va_end(ev.ap);
	}

	for(int i = 0; i < MAX_CALLBACKS && L.callbacks[i].fn; i++)
	{
		Callback *cb = &L.callbacks[i];
		if(level >= cb->level)
		{
			init_event(&ev, cb->udata);
			va_start(ev.ap, fmt);
			cb->fn(&ev);
			va_end(ev.ap);
		}
	}

	unlock();
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <math.h>
#include <string.h>

const double envRates[16] =
{
	256.0 / 0.002,
	256.0 / 0.03,
	256.0 / 0.06,
	256.0 / 0.09,
	256.0 / 0.14,
	256.0 / 0.21,
	256.0 / 0.31,
	256.0 / 0.47,
	256.0 / 0.70,
	256.0 / 1.0,
	256.0 / 1.6,
	256.0 / 2.4,
	256.0 / 3.5,
	256.0 / 5.0,
	256.0 / 8.0,
	256.0 / 12.0
};

static const double lfoRates[16] = {
	0.12 * 256.0,
	0.16 * 256.0,
	0.23 * 256.0,
	0.32 * 256.0,
	0.44 * 256.0,
	0.62 * 256.0,
	0.87 * 256.0,
	1.2 * 256.0,
	1.7 * 256.0,
	2.4 * 256.0,
	3.3 * 256.0,
	4.7 * 256.0,
	6.6 * 256.0,
	9.2 * 256.0,
	12.9 * 256.0,
	18.0 * 256.0
};

static const int lfoAmounts[16] = {
	0,
	1,
	2,
	4,
	6,
	9,
	12,
	17,
	24,
	34,
	48,
	67,
	93,
	131,
	183,
	256
};

static const int pulseWidths[16] = {
	239,
	237,
	234,
	231,
	227,
	223,
	218,
	213,
	207,
	199,
	191,
	181,
	171,
	158,
	144,
	127
};

static const int triangleRises[16] = {
	16,
	22,
	29,
	39,
	53,
	71,
	95,
	128,
	128,
	161,
	185,
	203,
	217,
	227,
	234,
	240
};

// sauce: Claude Opus 5
// Extra sine partials in semitones, indexed by the same pulse width nibble.
// 7 is the bare sine, below it the stack sits under the played note and above
// it over the note, so the shared LFO invert bit picks the side as it does for
// the noise tilt.
struct SineStack
{
	int8_t count;
	int8_t semitone[NUM_SINE_PARTIALS];
};

// sauce: Claude Opus 5
static const struct SineStack sineStacks[16] = {
	{2, {-4, -8}}, //  0  augmented, downward
	{2, {-3, -6}}, //  1  diminished, downward
	{1, {-9, 0}},  //  2  major sixth below
	{1, {-7, 0}},  //  3  fifth below
	{1, {-5, 0}},  //  4  fourth below
	{1, {-4, 0}},  //  5  major third below
	{1, {-3, 0}},  //  6  minor third below
	{0, {0, 0}},   //  7  bare sine
	{1, {3, 0}},   //  8  minor third
	{1, {4, 0}},   //  9  major third
	{1, {5, 0}},   // 10  fourth
	{1, {7, 0}},   // 11  fifth
	{1, {9, 0}},   // 12  major sixth
	{2, {3, 6}},   // 13  diminished
	{2, {4, 7}},   // 14  major triad
	{2, {7, 12}}   // 15  fifth + octave
};

// sauce: Claude Opus 5
// Q8 weights of a stack, root first, indexed by the number of added partials.
// Every row sums to 256, so even the worst case of all partials peaking in
// phase lands exactly on full scale and the four voice headroom budget is
// unchanged. The root keeps the largest share, so the played note stays the
// fundamental instead of turning into one member of a chord.
static const int sineWeights[NUM_SINE_PARTIALS + 1][NUM_SINE_PARTIALS + 1] = {
	{256, 0, 0},   // bare
	{154, 102, 0}, // dyad   0.60 / 0.40
	{128, 77, 51}  // triad  0.50 / 0.30 / 0.20
};

// sauce: Claude Opus 5
// 2^(n/12), indexed by semitone + 12
static const double semitoneRatios[25] = {
	0.5000000000000000, // -12
	0.5297315471619477,
	0.5612310241546865,
	0.5946035575013605,
	0.6299605249474366,
	0.6674199270850172,
	0.7071067811865476,
	0.7491535384383408,
	0.7937005259840998,
	0.8408964152537145,
	0.8908987181403393,
	0.9438743126816935,
	1.0000000000000000, // 0
	1.0594630943592953,
	1.1224620483093730,
	1.1892071150027210,
	1.2599210498948732,
	1.3348398541700344,
	1.4142135623730951,
	1.4983070768766815,
	1.5874010519681994,
	1.6817928305074290,
	1.7817974362806785,
	1.8877486253633868,
	2.0000000000000000 // 12
};

// sauce: Claude Opus 5
// Spectral tilt of the noise waveform, indexed by the same pulse width nibble.
// 128 is flat, below is a lowpass, above a highpass, at 16 units per octave.
static const int noiseTilts[16] = {
	16,
	32,
	48,
	64,
	80,
	96,
	112,
	128,
	142,
	156,
	170,
	184,
	198,
	212,
	226,
	240
};

// sauce: Claude Opus 5
#define NOISE_TILT_NEUTRAL 128
#define NOISE_TILT_MIN 16
#define NOISE_TILT_MAX 240
#define NOISE_TILT_LP_REF 16000.0f // lowpass corner in Hz at the neutral tilt
#define NOISE_TILT_HP_REF 80.0f    // highpass corner in Hz at the neutral tilt
#define NOISE_TILT_OCTAVE 16.0f    // tilt units per octave of corner frequency
#define NOISE_TILT_HP_CLOCK 0.25f  // highpass corner stays below this * LFSR clock
#define NOISE_TILT_TARGET 0.55f    // output RMS relative to the raw LFSR RMS
#define NOISE_TILT_MAX_GAIN 3.0f   // ceiling on the makeup gain

// sauce: Claude Opus 5
// The raw LFSR output is uniform (crest factor sqrt(3)) but anything filtered out
// of it is gaussian (crest factor ~3.15), so at a common peak ceiling the filtered
// signal can only carry 0.55 of the RMS. NOISE_TILT_TARGET applies to the neutral
// tilt as well, which costs 5.2 dB but keeps every width equally loud, so the LFO
// can sweep across the centre without a step.
static void audio_updateNoiseTilt(struct VoiceInternals *voiceIn, int tilt, int freq, int outputFrequency)
{
	float fs = (float)outputFrequency;
	float rho = (float)freq / fs;
	float fc = (tilt < NOISE_TILT_NEUTRAL ? NOISE_TILT_LP_REF : NOISE_TILT_HP_REF)
		* exp2f((float)(tilt - NOISE_TILT_NEUTRAL) / NOISE_TILT_OCTAVE);

	if(tilt > NOISE_TILT_NEUTRAL)
	{
		// a highpass reaching far past the LFSR clock leaves a train of decaying
		// spikes whose crest factor no makeup gain can be normalised against
		if(fc > 0.25f * fs)
			fc = 0.25f * fs;
		if(fc > NOISE_TILT_HP_CLOCK * (float)freq)
			fc = NOISE_TILT_HP_CLOCK * (float)freq;
	}

	float k = 1.0f - expf(-6.2831853f * fc / fs);
	if(k > 1.0f)
		k = 1.0f;
	if(k < 1.0e-6f)
		k = 1.0e-6f;

	// The LFSR output is an AR(1) process with a = 0.5 at its own clock rate, but
	// it is sample-and-held at the output rate, so the correlation the filter
	// actually sees depends on the note being played. Assuming a flat 0.5 here
	// overestimates the makeup gain by up to 15 dB at low pitch.
	float a = (rho < 1.0f) ? (1.0f - 0.5f * rho) : exp2f(-rho);
	float p = 1.0f - k;
	float ompa = (1.0f - a) + k * a; // 1 - p*a, grouped to avoid cancellation in float
	float den = (2.0f - k) * ompa;
	float v = (tilt < NOISE_TILT_NEUTRAL)
		? k * (2.0f - ompa) / den    // Var(lowpass) / Var(in)
		: 2.0f * (1.0f - a) * p * p / den; // Var(highpass) / Var(in)
	if(v < 1.0e-9f)
		v = 1.0e-9f;

	float gain = NOISE_TILT_TARGET / sqrtf(v);
	if(gain > NOISE_TILT_MAX_GAIN)
		gain = NOISE_TILT_MAX_GAIN;

	voiceIn->noiseTiltK = k;
	voiceIn->noiseTiltGain = gain;
	voiceIn->noiseTiltIndex = tilt;
	voiceIn->noiseTiltFreq = freq;
}

// sauce: Claude Opus 5
// The table holds one cycle in 256 steps, the low 8 bits of the phase
// interpolate between two of them, which keeps the distortion below -60 dB
// without a libm call in the sample loop.
static inline int32_t audio_sine(const int16_t *table, uint16_t phase)
{
	int i = phase >> 8;
	int frac = phase & 0xFF;
	return table[i] + (((int32_t)(table[i + 1] - table[i]) * frac) >> 8);
}

void audio_renderAudioBuffer(struct AudioRegisters *lifeRegisters, struct AudioRegisters *registers, struct AudioInternals *internals, int16_t *stereoOutput, int numSamples, int outputFrequency, int volume);

void audio_reset(struct Core *core)
{
	struct AudioInternals *internals = &core->machineInternals->audioInternals;

	// sauce: Claude Opus 5
	for(int i = 0; i < SINE_TABLE_SIZE; i++)
	{
		internals->sineTable[i] = (int16_t)lrintf(32767.0f * sinf(6.2831853f * (float)i / (float)SINE_TABLE_SIZE));
	}
	internals->sineTable[SINE_TABLE_SIZE] = internals->sineTable[0];

	for(int i = 0; i < NUM_VOICES; i++)
	{
		struct VoiceInternals *voiceIn = &internals->voices[i];
		voiceIn->noiseRandom = 0xABCD;
		voiceIn->lfoRandom = 0xABCD;
		// sauce: Claude Opus 5
		for(int p = 0; p < NUM_SINE_PARTIALS; p++)
		{
			voiceIn->partialAccumulator[p] = 0.0;
		}
		voiceIn->noiseTiltState = 0.0f;
		// 0 is never a legal tilt, so this forces a recompute before first use
		voiceIn->noiseTiltIndex = 0;
		voiceIn->noiseTiltFreq = 0;
	}
	internals->writeBufferIndex = -1;
}

void audio_bufferRegisters(struct Core *core)
{
	struct AudioRegisters *registers = &core->machine->audioRegisters;
	struct AudioInternals *internals = &core->machineInternals->audioInternals;

	// next buffer
	int writeBufferIndex = internals->writeBufferIndex;
	if(writeBufferIndex >= 0)
	{
		writeBufferIndex = (writeBufferIndex + 1) % NUM_AUDIO_BUFFERS;
	}
	else
	{
		writeBufferIndex = NUM_AUDIO_BUFFERS / 2;
	}

	// copy registers to buffer
	memcpy(&internals->buffers[writeBufferIndex], registers, sizeof(struct AudioRegisters));

	// reset "init" flags
	for(int v = 0; v < NUM_VOICES; v++)
	{
		struct Voice *voice = &registers->voices[v];
		voice->status.init = 0;
	}

	internals->writeBufferIndex = writeBufferIndex;
}

void audio_renderAudio(struct Core *core, int16_t *stereoOutput, int numSamples, int outputFrequency, int volume)
{
	struct AudioInternals *internals = &core->machineInternals->audioInternals;
	struct AudioRegisters *lifeRegisters = &core->machine->audioRegisters;

	int numSamplesPerUpdate = outputFrequency / 60 * NUM_CHANNELS;
	int offset = 0;

	while(offset < numSamples)
	{
		if(offset + numSamplesPerUpdate > numSamples)
		{
			numSamplesPerUpdate = numSamples - offset;
		}
		int readBufferIndex = internals->readBufferIndex;
		audio_renderAudioBuffer(lifeRegisters,
			&internals->buffers[readBufferIndex],
			internals,
			&stereoOutput[offset],
			numSamplesPerUpdate,
			outputFrequency,
			volume);
		if(internals->writeBufferIndex != -1 && internals->writeBufferIndex != readBufferIndex)
		{
			internals->readBufferIndex = (readBufferIndex + 1) % NUM_AUDIO_BUFFERS;
		}

		offset += numSamplesPerUpdate;
	}
}

void audio_renderAudioBuffer(struct AudioRegisters *lifeRegisters, struct AudioRegisters *registers, struct AudioInternals *internals, int16_t *stereoOutput, int numSamples, int outputFrequency, int volume)
{
	double overflow = 0x1000000;

	for(int v = 0; v < NUM_VOICES; v++)
	{
		struct Voice *voice = &registers->voices[v];
		if(voice->status.init)
		{
			voice->status.init = 0;

			struct VoiceInternals *voiceIn = &internals->voices[v];
			voiceIn->envState = EnvStateAttack;
			voiceIn->lfoHold = false;
			voiceIn->timeoutCounter = voice->length;
			if(voice->lfoAttr.envMode || voice->lfoAttr.trigger)
			{
				voiceIn->lfoAccumulator = 0.0;
			}
		}
	}

	int i = 0;
	while(i < numSamples)
	{
		int16_t leftOutput = 0;
		int16_t rightOutput = 0;

		if(internals->audioEnabled)
		{
			for(int v = 0; v < NUM_VOICES; v++)
			{
				struct Voice *voice = &registers->voices[v];
				struct VoiceInternals *voiceIn = &internals->voices[v];

				int freq = (voice->frequencyHigh << 8) | voice->frequencyLow;
				if(freq == 0)
					continue;

				int volume = voice->status.volume << 4;
				int pulseWidth = pulseWidths[voice->attr.pulseWidth];
				int triangleRise = triangleRises[voice->attr.pulseWidth];
				enum WaveType waveType = voice->attr.wave;

				// --- LFO ---

				uint8_t lfoAccu8Last = voiceIn->lfoAccumulator;
				if(!voiceIn->lfoHold)
				{
					double lfoRate = lfoRates[voice->lfoFrequency];
					double lfoAccumulator = voiceIn->lfoAccumulator + lfoRate / (double)outputFrequency;
					if(voice->lfoAttr.envMode && lfoAccumulator >= 255.0)
					{
						lfoAccumulator = 255.0;
						voiceIn->lfoHold = true;
					}
					else if(lfoAccumulator >= 256.0)
					{
						// avoid overflow and loss of precision
						lfoAccumulator -= 256.0;
					}
					voiceIn->lfoAccumulator = lfoAccumulator;
				}
				uint8_t lfoAccu8 = voiceIn->lfoAccumulator;
				uint8_t lfoSample = 0;

				enum LFOWaveType lfoWaveType = voice->lfoAttr.wave;
				switch(lfoWaveType)
				{
				case LFOWaveTypeTriangle: {
					lfoSample = ((lfoAccu8 & 0x80) ? ~(lfoAccu8 << 1) : (lfoAccu8 << 1));
					break;
				}
				case LFOWaveTypeSawtooth: {
					lfoSample = ~lfoAccu8;
					break;
				}
				case LFOWaveTypeSquare: {
					lfoSample = (lfoAccu8 & 0x80) ? 0x00 : 0xFF;
					break;
				}
				case LFOWaveTypeRandom: {
					if((lfoAccu8 & 0x80) != (lfoAccu8Last & 0x80))
					{
						uint16_t r = voiceIn->lfoRandom;
						uint16_t bit = ((r >> 0) ^ (r >> 2) ^ (r >> 3) ^ (r >> 5)) & 1;
						voiceIn->lfoRandom = (r >> 1) | (bit << 15);
					}
					lfoSample = voiceIn->lfoRandom & 0xFF;
					break;
				}
				}

				int freqAmount = lfoAmounts[voice->lfoOscAmount];
				int volAmount = voice->lfoVolAmount;
				int pwAmount = voice->lfoPWAmount;

				int freqMod = freq * lfoSample * freqAmount >> 16;
				if(voice->lfoAttr.invert)
					freq -= freqMod;
				else
					freq += freqMod;
				if(freq < 1)
					freq = 1;
				if(freq > 65535)
					freq = 65535;

				if(voice->lfoAttr.invert)
				{
					volume -= volume * lfoSample * volAmount >> 12;
				}
				else
				{
					volume -= volume * (~lfoSample & 0xFF) * volAmount >> 12;
				}
				if(volume < 0)
					volume = 0;
				if(volume > 255)
					volume = 255;

				int pwMod = lfoSample * pwAmount >> 4;
				if(voice->lfoAttr.invert)
				{
					pulseWidth -= pwMod;
					triangleRise -= pwMod;
				}
				else
				{
					pulseWidth += pwMod;
					triangleRise += pwMod;
				}
				if(pulseWidth < 16)
					pulseWidth = 16;
				if(pulseWidth > 239)
					pulseWidth = 239;
				if(triangleRise < 16)
					triangleRise = 16;
				if(triangleRise > 240)
					triangleRise = 240;

				// sauce: Claude Opus 5
				// the noise tilt shares the width nibble and the same modulation,
				// so an LFO sweeps it at the full 256 step resolution
				int noiseTilt = NOISE_TILT_NEUTRAL;
				if(waveType == WaveTypeNoise)
				{
					noiseTilt = noiseTilts[voice->attr.pulseWidth];
					if(voice->lfoAttr.invert)
						noiseTilt -= pwMod;
					else
						noiseTilt += pwMod;
					if(noiseTilt < NOISE_TILT_MIN)
						noiseTilt = NOISE_TILT_MIN;
					if(noiseTilt > NOISE_TILT_MAX)
						noiseTilt = NOISE_TILT_MAX;
				}

				// sauce: Claude Opus 5
				// the sine reads the width nibble as an interval, which is
				// discrete, so the width LFO steps the index instead of gliding
				// through it. The rounding lets an amount of 15 reach both ends.
				int sineInterval = 0;
				if(waveType == WaveTypeSine)
				{
					int step = (pwMod + 8) >> 4;
					sineInterval = voice->lfoAttr.invert ? (voice->attr.pulseWidth - step)
														 : (voice->attr.pulseWidth + step);
					if(sineInterval < 0)
						sineInterval = 0;
					if(sineInterval > 15)
						sineInterval = 15;
				}

				//  if (i == 0 && v == 0) printf("pulseWidth %d\n", pulseWidth);

				// --- WAVEFORM GENERATOR ---

				uint16_t accu16Last = ((uint32_t)voiceIn->accumulator >> 4) & 0xFFFF;
				double phaseInc = (double)freq * 65536.0 / (double)outputFrequency;
				double accumulator = voiceIn->accumulator + phaseInc;
				if(accumulator >= overflow)
				{
					// avoid overflow and loss of precision
					accumulator -= overflow;
				}
				voiceIn->accumulator = accumulator;
				uint16_t accu16 = ((uint32_t)voiceIn->accumulator >> 4) & 0xFFFF;

				uint16_t sample = 0x7FFF; // silence

				switch(waveType)
				{
				case WaveTypeSine: {
					// sauce: Claude Opus 5
					// the played note plus up to two partials at fixed musical
					// intervals, the phases free running so a stack that is
					// already ringing keeps its beat pattern
					const struct SineStack *stack = &sineStacks[sineInterval];
					const int *weight = sineWeights[stack->count];
					int32_t mix = audio_sine(internals->sineTable, accu16) * weight[0];

					for(int p = 0; p < stack->count; p++)
					{
						double partial = voiceIn->partialAccumulator[p]
							+ phaseInc * semitoneRatios[stack->semitone[p] + 12];
						if(partial >= overflow)
						{
							partial -= overflow;
						}
						voiceIn->partialAccumulator[p] = partial;
						uint16_t partialAccu16 = ((uint32_t)partial >> 4) & 0xFFFF;
						mix += audio_sine(internals->sineTable, partialAccu16) * weight[p + 1];
					}
					sample = (uint16_t)((mix >> 8) + 0x7FFF);
					break;
				}
				case WaveTypePulse: {
					sample = ((accu16 >> 8) > pulseWidth) ? 0xFFFF : 0x0000;
					break;
				}
				case WaveTypeTriangle: {
					// up, down, up
					uint32_t rise = (uint32_t)triangleRise << 8;
					uint16_t phase = accu16 + (uint16_t)(rise >> 1);
					uint32_t s = (phase < rise)
						? (((uint32_t)phase << 16) / rise)
						: (((uint32_t)(0x10000 - phase) << 16) / (0x10000 - rise));
					sample = (s > 0xFFFF) ? 0xFFFF : (uint16_t)s;
					break;
				}
				case WaveTypeNoise: {
					// sauce: Claude Opus 5
					// bit 12 of accu16 toggles 16 times per cycle, so the LFSR clock
					// rate in Hz equals the raw frequency register. Count the
					// crossings instead of detecting one, or the clock saturates at
					// one step per output sample above freq == outputFrequency.
					int steps = (((uint32_t)accu16 >> 12) - ((uint32_t)accu16Last >> 12)) & 0x0F;
					while(steps--)
					{
						uint16_t r = voiceIn->noiseRandom;
						uint16_t bit = ((r >> 0) ^ (r >> 2) ^ (r >> 3) ^ (r >> 5)) & 1;
						voiceIn->noiseRandom = (r >> 1) | (bit << 15);
					}

					// sauce: Claude Opus 5
					float x = (float)((int32_t)voiceIn->noiseRandom - 0x7FFF);
					if(noiseTilt == NOISE_TILT_NEUTRAL)
					{
						// flat: no filter, only the trim that keeps the widths level
						sample = (uint16_t)((int32_t)(x * NOISE_TILT_TARGET) + 0x7FFF);
					}
					else
					{
						if(noiseTilt != voiceIn->noiseTiltIndex || freq != voiceIn->noiseTiltFreq)
						{
							audio_updateNoiseTilt(voiceIn, noiseTilt, freq, outputFrequency);
						}

						float y = voiceIn->noiseTiltState + voiceIn->noiseTiltK * (x - voiceIn->noiseTiltState);
						voiceIn->noiseTiltState = y;

						float o = voiceIn->noiseTiltGain * ((noiseTilt < NOISE_TILT_NEUTRAL) ? y : (x - y));
						// clamp before the cast, both to keep the 4 voice sum inside
						// int16 and to keep the rounding below unbiased
						if(o > 32768.0f)
							o = 32768.0f;
						else if(o < -32767.0f)
							o = -32767.0f;
						sample = (uint16_t)(((int32_t)(o + 32768.5f) - 32768) + 0x7FFF);
					}
					break;
				}
				}

				// --- TIMEOUT ---

				if(voice->attr.timeout)
				{
					voiceIn->timeoutCounter -= 60.0 / outputFrequency;
					if(voiceIn->timeoutCounter <= 0.0)
					{
						voiceIn->timeoutCounter = 0.0;
						voice->status.gate = 0;
					}
				}

				// --- ENVELOPE GENERATOR ---

				if(!voice->status.gate)
				{
					voiceIn->envState = EnvStateRelease;
				}

				switch(voiceIn->envState)
				{
				case EnvStateAttack:
					voiceIn->envCounter += envRates[voice->envA] / outputFrequency;
					if(voiceIn->envCounter >= 255.0)
					{
						voiceIn->envCounter = 255.0;
						voiceIn->envState = EnvStateDecay;
					}
					break;

				case EnvStateDecay: {
					// sauce: Claude Opus 5
					// stop on the sustain level, a fast decay toward 0 would
					// otherwise land below it and turn the volume negative
					double sustain = voice->envS * 16.0;
					if(voiceIn->envCounter > sustain)
					{
						voiceIn->envCounter -= envRates[voice->envD] / outputFrequency;
						if(voiceIn->envCounter < sustain)
						{
							voiceIn->envCounter = sustain;
						}
					}
					break;
				}

				case EnvStateRelease:
					if(voiceIn->envCounter > 0.0)
					{
						voiceIn->envCounter -= envRates[voice->envR] / outputFrequency;
						if(voiceIn->envCounter < 0.0)
						{
							voiceIn->envCounter = 0.0;
						}
					}
					break;
				}

				// --- OUTPUT ---

				// sauce: Claude Opus 5
				// the gain keeps the fractional envelope, truncated to 8 bit the
				// envelope moves in audible steps, a zipper noise that the
				// harmonics of the other waves mask but a sine does not
				int32_t gain = (int32_t)(volume * voiceIn->envCounter);

				// output peak to system registers
				lifeRegisters->voices[v].peak = gain >> 8;

				int16_t voiceSample =
					(((int32_t)(sample - 0x7FFF)) * gain) >> 18; // 16 bit for volume and envelope, 2 bit for global
				if(voice->status.mix & 0x01)
				{
					leftOutput += voiceSample;
				}
				if(voice->status.mix & 0x02)
				{
					rightOutput += voiceSample;
				}
			}

			// filter

			int32_t *filterBufferL = internals->filterBuffer[0];
			int32_t *filterBufferR = internals->filterBuffer[1];

			for(int f = AUDIO_FILTER_BUFFER_SIZE - 1; f > 0; f--)
			{
				filterBufferL[f] = filterBufferL[f - 1];
				filterBufferR[f] = filterBufferR[f - 1];
			}
			filterBufferL[0] = leftOutput;
			filterBufferR[0] = rightOutput;

			leftOutput = ((filterBufferL[0] >> 2) + (filterBufferL[1] >> 1) + (filterBufferL[2] >> 2));
			rightOutput = ((filterBufferR[0] >> 2) + (filterBufferR[1] >> 1) + (filterBufferR[2] >> 2));
		}

		stereoOutput[i++] = leftOutput >> volume;
		stereoOutput[i++] = rightOutput >> volume;
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <assert.h>
#include <stdbool.h>
#include <string.h>

void machine_init(struct Core *core)
{
	assert(sizeof(struct Machine) == VM_SIZE);
}

void machine_reset(struct Core *core, bool resetPersistent)
{
	// video ram, working ram
	memset(core->machine, 0, 0xE000);

	if(resetPersistent)
	{
		// persistent ram
		memset(core->machine->persistentRam, 0, PERSISTENT_RAM_SIZE);
	}

	// TODO: memset(core->machine->nothing2, 0, VM_SIZE - 0x0FB00);

	// sprite
	memset((void *)&(core->machine->spriteRegisters), 0, sizeof(struct SpriteRegisters));
	memset((void *)&(core->machine->colorRegisters), 0, sizeof(struct ColorRegisters));
	memset((void *)&(core->machine->videoRegisters), 0, sizeof(struct VideoRegisters));
	memset((void *)&(core->machine->dmaRegisters), 0, sizeof(struct DmaRegisters));
	memset((void *)&(core->machine->audioRegisters), 0, sizeof(struct AudioRegisters));
	memset((void *)&(core->machine->ioRegisters), 0, sizeof(struct IORegisters));

	// // rom
	// memset(core->machine->cartridgeRom, 0, 0x10000);

	memset(core->machineInternals, 0, sizeof(struct MachineInternals));
	audio_reset(core);

	pcg32_srandom_r(&core->interpreter->defaultRng, 4715711917271117164, (intptr_t)&core->interpreter->defaultRng);
}

int machine_peek(struct Core *core, int address)
{
	if((address < 0) // outside mapped memory
	   || (address > VM_MAX)      // outside mapped memory
	   // || (address >= 0x0f800 && address < 0x0fb00) // nothing 1
	   || (address >= 0x0fefc && address < 0x0ff00)      // nothing 2
	   || (address >= 0x0ff34 && address < 0x0ff40)      // nothing 3
	   || (address >= 0x0ff94 && address < 0x0ffa0)      // nothing 4
	   || (address >= 0x0ffb0 && address < 0x10000)      // nothing 5
	   )
	{
		return -1;
	}

	else if(address >= 0x0e000 && address < 0x0fb00) // persistent
	{
		if(!core->machineInternals->hasAccessedPersistent)
		{
			delegate_persistentRamWillAccess(core, core->machine->persistentRam, PERSISTENT_RAM_SIZE);
			core->machineInternals->hasAccessedPersistent = true;
		}
	}

	// manually mapped
	else if(address == 0x0ffa6)
		return core->interpreter->cycles & 0xff;
	else if(address == 0x0ffa7)
		return (core->interpreter->cycles >> 8) & 0xff;
	else if(address == 0x0ffa8)
		return (core->interpreter->cycles >> 16) & 0xff;
	else if(address == 0x0ffa9)
		return (core->interpreter->cycles >> 24) & 0xff;

	else if(address == 0x0ffaa)
		return core->interpreter->numSimpleVariables & 0xff;
	else if(address == 0x0ffab)
		return (core->interpreter->numSimpleVariables >> 8) & 0xff;

	else if(address == 0x0ffac)
		return core->interpreter->numArrayVariables & 0xff;
	else if(address == 0x0ffad)
		return (core->interpreter->numArrayVariables >> 8) & 0xff;

	else if(address == 0x0ffae)
		return core->interpreter->numLabelStackItems & 0xff;
	else if(address == 0x0ffaf)
		return (core->interpreter->numLabelStackItems >> 8) & 0xff;

	machine_checkForTrakedMemoryAccess(core, (uint16_t)address, true, false);

	// read byte
	return *(uint8_t *)((uint8_t *)core->machine + address);
}

int16_t machine_peek_short(struct Core *core, int address, enum ErrorCode *errorCode)
{
	*errorCode = ErrorNone;
	int peek1 = machine_peek(core, address);
	int peek2 = machine_peek(core, address + 1);
	if(peek1 < 0 || peek2 < 0)
		*errorCode = ErrorIllegalMemoryAccess;
	return peek1 | (peek2 << 8); // MAY return negative number, and it's ok
}

int32_t machine_peek_long(struct Core *core, int address, enum ErrorCode *errorCode)
{
	*errorCode = ErrorNone;
	int peek1 = machine_peek(core, address);
	int peek2 = machine_peek(core, address + 1);
	int peek3 = machine_peek(core, address + 2);
	int peek4 = machine_peek(core, address + 3);
	if(peek1 < 0 || peek2 < 0 || peek3 < 0 || peek4 < 0)
		*errorCode = ErrorIllegalMemoryAccess;
	return peek1 | (peek2 << 8) | (peek3 << 16) | (peek4 << 24);
}

bool machine_poke(struct Core *core, int address, int value)
{
	if((address < 0) // outside mapped memory
	   || (address >= 0x10000)      // ROM
	   // || (address >= 0x0f800 && address < 0x0fb00) // nothing 1
	   || (address >= 0x0fefc && address < 0x0ff00)      // nothing 2
	   || (address >= 0x0ff34 && address < 0x0ff40)      // nothing 3
	   || (address >= 0x0ff88 && address < 0x0ffa0)      // nothing 4
	   || (address >= 0x0ffb0 && address < 0x10000)      // nothing 5
	   || (address >= 0x0ffa6 && address < 0x0ffb0)      // manually mapped
	   )
	{
		return false;
	}
	else if(address >= 0x0e000 && address < 0x0fb00) // persistent
	{
		if(!core->machineInternals->hasAccessedPersistent)
		{
			delegate_persistentRamWillAccess(core, core->machine->persistentRam, PERSISTENT_RAM_SIZE);
			core->machineInternals->hasAccessedPersistent = true;
		}
		core->machineInternals->hasChangedPersistent = true;
	}
	else if(address >= 0x0ff70 && address < 0x0ffa0) // io registers
	{
		if(address == 0xff86)
		{
		} // haptic
		else
			return false; // read only
	}

	machine_checkForTrakedMemoryAccess(core, (uint16_t)address, false, true);

	// write byte
	*(uint8_t *)((uint8_t *)core->machine + address) = value & 0xFF;

	if(address == 0x0ff70 + 0x15) // IOStatus
	{
		delegate_controlsDidChange(core);
	}
	else if(address >= 0x0ff40 && address < 0x0ff70) // AudioRegisters
	{
		machine_enableAudio(core);
	}

	return true;
}

bool machine_poke_short(struct Core *core, int address, int16_t value)
{
	bool poke1 = machine_poke(core, address, value);
	bool poke2 = machine_poke(core, address + 1, value >> 8);
	if(!poke1 || !poke2)
		return false;
	return true;
}

bool machine_poke_long(struct Core *core, int address, int32_t value)
{
	bool poke1 = machine_poke(core, address, value);
	bool poke2 = machine_poke(core, address + 1, value >> 8);
	bool poke3 = machine_poke(core, address + 2, value >> 16);
	bool poke4 = machine_poke(core, address + 3, value >> 24);
	if(!poke1 || !poke2 || !poke3 || !poke4)
		return false;
	return true;
}
void machine_enableAudio(struct Core *core)
{
	if(!core->machineInternals->audioInternals.audioEnabled)
	{
		core->machineInternals->audioInternals.audioEnabled = true;
		delegate_controlsDidChange(core);
	}
}

void machine_suspendEnergySaving(struct Core *core, int numUpdates)
{
	if(core->machineInternals->energySavingTimer < numUpdates)
	{
		core->machineInternals->energySavingTimer = numUpdates;
	}
}

void machine_trackMemory(struct Core *core, uint16_t address, bool read, bool write)
{
	// modify existing track
	for(int i = 0; i < core->machineInternals->numMemoryTracks; i++)
	{
		struct MemoryTrack *track = &core->machineInternals->memoryTracks[i];
		if(track->address == address)
		{
			if(read)
				track->read = true;
			if(write)
				track->write = true;
			return;
		}
	}
	// add new track
	if(core->machineInternals->numMemoryTracks < MAX_MEMORY_TRACK)
	{
		struct MemoryTrack *track = &core->machineInternals->memoryTracks[core->machineInternals->numMemoryTracks++];
		track->address = address;
		track->read = read;
		track->write = write;
	}
}

void machine_checkForTrakedMemoryAccess(struct Core *core, uint16_t address, bool read, bool write)
{
	if(core->interpreter->state == StatePaused)
		return;
	for(int i = 0; i < core->machineInternals->numMemoryTracks; i++)
	{
		struct MemoryTrack *track = &core->machineInternals->memoryTracks[i];
		if(track->address == address)
		{
			if((read && track->read) || (write && track->write))
			{
				trigger_debugger(core);
			}
			return;
		}
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdint.h>
#include <string.h>

#define OVERLAY_FLAG (1 << 6)

// original lowresnx background color
#if ABGR
// AABBGGRR
#define COMPAT_BACKGROUND 0xff4c6001
#else
#define COMPAT_BACKGROUND 0xff01604c
#endif

// FAMICUBE
uint32_t better_palette[] = {
	0xff000000,
	0xffe03c28,
	0xffffffff,
	0xffd7d7d7,
	0xffa8a8a8,
	0xff7b7b7b,
	0xff343434,
	0xff151515,
	0xff0d2030,
	0xff415d66,
	0xff71a6a1,
	0xffbdffca,
	0xff25e2cd,
	0xff0a98ac,
	0xff005280,
	0xff00604b,
	0xff20b562,
	0xff58d332,
	0xff139d08,
	0xff004e00,
	0xff172808,
	0xff376d03,
	0xff6ab417,
	0xff8cd612,
	0xffbeeb71,
	0xffeeffa9,
	0xffb6c121,
	0xff939717,
	0xffcc8f15,
	0xffffbb31,
	0xffffe737,
	0xfff68f37,
	0xffad4e1a,
	0xff231712,
	0xff5c3c0d,
	0xffae6c37,
	0xffc59782,
	0xffe2d7b5,
	0xff4f1507,
	0xff823c3d,
	0xffda655e,
	0xffe18289,
	0xfff5b784,
	0xffffe9c5,
	0xffff82ce,
	0xffcf3c71,
	0xff871646,
	0xffa328b3,
	0xffcc69e4,
	0xffd59cfc,
	0xfffec9ed,
	0xffe2c9ff,
	0xffa675fe,
	0xff6a31ca,
	0xff5a1991,
	0xff211640,
	0xff3d34a5,
	0xff6264dc,
	0xff9ba0ef,
	0xff98dcff,
	0xff5ba8ff,
	0xff0a89ff,
	0xff024aca,
	0xff00177d,
};

int video_getCharacterPixel(struct Character *character, int x, int y)
{
	int b0 = (character->data[y] >> (7 - x)) & 0x01;
	int b1 = (character->data[y | 8] >> (7 - x)) & 0x01;
	return b0 | (b1 << 1);
}

void video_renderPlane(struct Character *characters, struct Plane *plane, int sizeMode, int y, int scrollX, int scrollY, int overlayFlag, uint8_t *scanlineBuffer, bool opaque, bool doubledX, bool doubledY)
{
	int divShift = sizeMode ? 4 : 3; // TODO: deleteme
	int planeY = (y + scrollY) >> (doubledY ? 1 : 0);
	int row = (planeY >> divShift) & ROWS_MASK;
	int cellY = planeY & 7;

	int x = 0;
	int b = 0;
	uint8_t d0 = 0;
	uint8_t d1 = 0;
	uint8_t pal = 0;
	uint8_t pri = 0;

	int x_advance = doubledX ? 0 : 1; // will advance 1 pixel over two when doubledX is true
	int x_next_char = doubledX ? 15 : 7;
	int x_to_planeX = doubledX ? 1 : 0;

	int pre = scrollX & (doubledX ? 15 : 7);

	while(x < SCREEN_WIDTH)
	{
		if(!b)
		{
			int planeX = (x + scrollX) >> x_to_planeX;
			int column = (planeX >> divShift) & COLS_MASK;
			struct Cell *cell = &plane->cells[row][column];

			int index = cell->character;
			if(sizeMode)
			{
				index += (cell->attr.flipX ? (planeX >> 3) + 1 : planeX >> 3) & 1;
				index += ((cell->attr.flipY ? (planeY >> 3) + 1 : planeY >> 3) & 1) << 4;
			}

			struct Character *character = &characters[index];
			pal = cell->attr.palette << 2;
			pri = cell->attr.priority << 7;

			int fcy = cell->attr.flipY ? (7 - cellY) : cellY;
			d0 = character->data[fcy];
			d1 = character->data[fcy | 8];
			if(cell->attr.flipX)
			{
				// reverse bits hack from
				// http://graphics.stanford.edu/~seander/bithacks.html#ReverseByteWith32Bits
				d0 = ((d0 * 0x0802LU & 0x22110LU) | (d0 * 0x8020LU & 0x88440LU)) * 0x10101LU >> 16;
				d1 = ((d1 * 0x0802LU & 0x22110LU) | (d1 * 0x8020LU & 0x88440LU)) * 0x10101LU >> 16;
			}
		}

		if(pre)
		{
			--pre;
		}
		else
		{
			if(pri >= (*scanlineBuffer >> 7))
			{
				int pixel = ((d0 >> 7) & 1) | ((d1 >> 6) & 2);
				// if color is not zero, replace it by the new color, I guess
				if(pixel || (pixel == 0 && opaque))
				{
					*scanlineBuffer = pixel | pal | pri | overlayFlag;
				}
			}
			++scanlineBuffer;
			++x;
		}

		d0 <<= x_advance;
		d1 <<= x_advance;
		if(doubledX)
			x_advance = (x_advance + 1) & 1;
		b = (b + 1) & x_next_char;
	}
}

void video_renderSprites(struct SpriteRegisters *reg, struct VideoRam *ram, int y, uint8_t *scanlineBuffer, uint8_t *scanlineSpriteBuffer)
{
	for(int i = NUM_SPRITES - 1; i >= 0; i--)
	{
		struct Sprite *sprite = &reg->sprites[i];
		if((sprite->x / 16) != 0 || (sprite->y / 16) != 0)
		{
			int spriteY = y - (sprite->y / 16) + SPRITE_OFFSET_Y;
			int size = (sprite->attr.size + 1) << 3;
			if(spriteY >= 0 && spriteY < size)
			{
				if(sprite->attr.flipY)
				{
					spriteY = size - spriteY - 1;
				}
				int charIndex = sprite->character + ((spriteY >> 3) << 4);
				if(sprite->attr.flipX)
				{
					charIndex += sprite->attr.size;
				}
				int minX = (sprite->x / 16) - SPRITE_OFFSET_X;
				int maxX = minX + size;
				if(minX < 0)
				{
					int skip = -minX >> 3;
					if(sprite->attr.flipX)
					{
						charIndex -= skip;
					}
					else
					{
						charIndex += skip;
					}
				}
				if(minX < 0)
					minX = 0;
				if(maxX > SCREEN_WIDTH)
					maxX = SCREEN_WIDTH;
				uint8_t *buffer = &scanlineSpriteBuffer[minX];
				int spriteX = minX - (int)(sprite->x / 16) + SPRITE_OFFSET_X;
				if(sprite->attr.flipX)
				{
					spriteX = size - spriteX - 1;
				}
				struct Character *character = &ram->characters[charIndex];
				for(int x = minX; x < maxX; x++)
				{
					int pixel = video_getCharacterPixel(character, spriteX & 0x07, spriteY & 0x07);
					if(pixel)
					{
						*buffer = pixel | (sprite->attr.palette << 2) | (sprite->attr.priority << 7);
					}
					buffer++;
					if(sprite->attr.flipX)
					{
						if(!(spriteX & 0x07))
						{
							character--;
						}
						spriteX--;
					}
					else
					{
						spriteX++;
						if(!(spriteX & 0x07))
						{
							character++;
						}
					}
				}
			}
		}
	}
	for(int x = 0; x < SCREEN_WIDTH; x++)
	{
		int pixel = *scanlineSpriteBuffer;
		if(pixel && (pixel >> 7) >= (*scanlineBuffer >> 7))
		{
			*scanlineBuffer = pixel;
		}
		scanlineSpriteBuffer++;
		scanlineBuffer++;
	}
}

// Visible screen size, with the same fallback as core_handleInput
static void video_getShownSize(struct Core *core, int *sw, int *sh)
{
	struct IORegisters *io = &core->machine->ioRegisters;

	*sw = io->shown.width != 0 ? io->shown.width : SCREEN_WIDTH;
	*sh = io->shown.height != 0 ? io->shown.height : SCREEN_HEIGHT;

	if(*sw > SCREEN_WIDTH) *sw = SCREEN_WIDTH;
	if(*sh > SCREEN_HEIGHT) *sh = SCREEN_HEIGHT;
}

void video_getCompatOffset(struct Core *core, int *offX, int *offY)
{
	int sw, sh;
	video_getShownSize(core, &sw, &sh);

	// truncated toward zero, so a negative offset crops the same amount
	// a positive one would pad
	*offX = (sw - COMPAT_WIDTH) / 2;
	*offY = (sh - COMPAT_HEIGHT) / 2;
}

void video_renderScreen(struct Core *core, uint32_t *outputBuffer, int pitch)
{
	uint8_t scanlineBuffer[SCREEN_WIDTH];
	uint8_t scanlineSpriteBuffer[SCREEN_WIDTH];

	struct VideoRam *ram = &core->machine->videoRam;
	struct VideoRegisters *reg = &core->machine->videoRegisters;
	struct SpriteRegisters *sreg = &core->machine->spriteRegisters;
	struct ColorRegisters *creg = &core->machine->colorRegisters;
	struct MachineInternals *mi = core->machineInternals;

	// the output buffer is always SCREEN_WIDTHxSCREEN_HEIGHT, only its top left
	// shown.widthxshown.height corner is visible on the device
	const int bufWidth = pitch / (int)sizeof(uint32_t);

	int lineCount = SCREEN_HEIGHT; // scanlines to render, visible or not
	int srcX = 0, srcY = 0; // first scanline column and first scanline to copy
	int dstX = 0, dstY = 0; // where they land in the output buffer
	int copyW = SCREEN_WIDTH;
	int copyH = SCREEN_HEIGHT;

	if(core->interpreter->compat)
	{
		int sw, sh;
		video_getShownSize(core, &sw, &sh);
		if(sw > bufWidth)
			sw = bufWidth;

		lineCount = COMPAT_HEIGHT;

		int offX, offY;
		video_getCompatOffset(core, &offX, &offY);

		// center the compatibility area, or center crop it when the visible
		// screen is too small for it
		if(offX >= 0)
		{
			dstX = offX;
			copyW = COMPAT_WIDTH;
		}
		else
		{
			srcX = -offX;
			copyW = sw;
		}
		if(offY >= 0)
		{
			dstY = offY;
			copyH = COMPAT_HEIGHT;
		}
		else
		{
			srcY = -offY;
			copyH = sh;
		}

		// fill the visible screen with the original lowresnx background color
		for(int y = 0; y < sh; y++)
		{
			uint32_t *outputPixel = (uint32_t *)((uint8_t *)outputBuffer + y * pitch);
			for(int x = 0; x < sw; x++)
				*outputPixel++ = COMPAT_BACKGROUND;
		}
	}

	if(copyW > bufWidth - dstX)
		copyW = bufWidth - dstX;

	for(int y = 0; y < lineCount; y++)
	{
		reg->rasterLine = y;
		itp_runInterrupt(core, InterruptTypeRaster);
		memset(scanlineBuffer, 0, sizeof(scanlineBuffer));

		bool skip = (core->interpreter->interruptOverCycles > 0);
		if(!skip)
		{
			if(reg->attr.planeDEnabled)
			{
				int scrollX = reg->scrollDX & (reg->attr.planeDDoubled ? 0x3ff : 0x1ff);
				int scrollY = reg->scrollDY & (reg->attr.planeDDoubled ? 0x3ff : 0x1ff);
				video_renderPlane(ram->characters,
					&ram->planeD,
					0,
					y,
					scrollX,
					scrollY,
					0,
					scanlineBuffer,
					mi->planeColor0IsOpaque[3],
					reg->attr.planeDDoubled,
					reg->attr.planeDDoubled);
			}
			if(reg->attr.planeCEnabled)
			{
				int scrollX = reg->scrollCX & (reg->attr.planeCDoubled ? 0x3ff : 0x1ff);
				int scrollY = reg->scrollCY & (reg->attr.planeCDoubled ? 0x3ff : 0x1ff);
				video_renderPlane(ram->characters,
					&ram->planeC,
					0,
					y,
					scrollX,
					scrollY,
					0,
					scanlineBuffer,
					mi->planeColor0IsOpaque[2],
					reg->attr.planeCDoubled,
					reg->attr.planeCDoubled);
			}
			if(reg->attr.planeBEnabled)
			{
				int scrollX = reg->scrollBX & (reg->attr.planeBDoubled ? 0x3ff : 0x1ff);
				int scrollY = reg->scrollBY & (reg->attr.planeBDoubled ? 0x3ff : 0x1ff);
				video_renderPlane(ram->characters,
					&ram->planeB,
					0,
					y,
					scrollX,
					scrollY,
					0,
					scanlineBuffer,
					mi->planeColor0IsOpaque[1],
					reg->attr.planeBDoubled,
					reg->attr.planeBDoubled);
			}
			if(reg->attr.planeAEnabled)
			{
				int scrollX = reg->scrollAX & (reg->attr.planeADoubled ? 0x3ff : 0x1ff);
				int scrollY = reg->scrollAY & (reg->attr.planeADoubled ? 0x3ff : 0x1ff);
				video_renderPlane(ram->characters,
					&ram->planeA,
					0,
					y,
					scrollX,
					scrollY,
					0,
					scanlineBuffer,
					mi->planeColor0IsOpaque[0],
					reg->attr.planeADoubled,
					reg->attr.planeADoubled);
			}
			if(reg->attr.spritesEnabled)
			{
				memset(scanlineSpriteBuffer, 0, sizeof(scanlineSpriteBuffer));
				video_renderSprites(sreg, ram, y, scanlineBuffer, scanlineSpriteBuffer);
			}
		}

		// overlay
		video_renderPlane((struct Character *)overlayCharacters,
			&core->overlay->plane,
			0,
			y,
			0,
			0,
			OVERLAY_FLAG,
			scanlineBuffer,
			0,
			0,
			0);

		// scanline outside of the visible screen, it still had to be rendered
		// for the raster interrupt
		if(y < srcY || y >= srcY + copyH)
			continue;

		uint32_t *outputPixel = (uint32_t *)((uint8_t *)outputBuffer + (dstY + y - srcY) * pitch) + dstX;

		for(int x = 0; x < copyW; x++)
		{
			int colorIndex = scanlineBuffer[srcX + x] & 0x1F;
			int color = (scanlineBuffer[srcX + x] & OVERLAY_FLAG)
			? overlayColors[colorIndex]
			: skip
			? 0
			: creg->colors[colorIndex];

			uint32_t c = better_palette[color & 63];

#if ABGR
			uint32_t a = (c >> 24) & 0xff;
			uint32_t r = (c >> 16) & 0xff;
			uint32_t g = (c >> 8) & 0xff;
			uint32_t b = c & 0xff;
			c = (a << 24) | (b << 16) | (g << 8) | r;
#endif
			*outputPixel = c;
			++outputPixel;
		}
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <math.h>
#include <string.h>

void overlay_init(struct Core *core)
{
	struct TextLib *lib = &core->overlay->textLib;
	lib->core = core;
	lib->bg = OVERLAY_BG;
	lib->windowBg = OVERLAY_BG;
	lib->charAttr.priority = 1;
	lib->charAttr.palette = 1;
	lib->fontCharOffset = 0;
	// TODO: This is too early the window dimension is not know yet
	lib->windowX = 0;
	lib->windowY = 0;
	lib->windowWidth = 216 / 8;
	lib->windowHeight = 384 / 8 - 1; // give space for message
	lib->cursorX = 0;
	lib->cursorY = 0;
}

void overlay_updateLayout(struct Core *core, struct CoreInput *input)
{
	// TODO: why this is not in core_handleInput
	struct IORegisters *io = &core->machine->ioRegisters;
	struct TextLib *lib = &core->overlay->textLib;
	int k = io->keyboardHeight;
	int oldHeight = lib->windowHeight;
#if SIMULATED_KEYBOARD
	if(core->interpreter->simulatedKeyboardOn)
		k = 154;
#endif
	int b = io->safe.bottom > k ? io->safe.bottom : k;
	int new_height = io->shown.height / 8 - (io->safe.top + 7) / 8 - (b + 7) / 8 - 1; // give

	// keyboard has been shown, make sure to scroll the overlay
	if(k > 0 && new_height < oldHeight)
	{
		// how many cells are covered by the keyboard
		int cursor_y = lib->cursorY + lib->windowY;
		// int new_bottom = io->shown.height / 8 - (lib->windowY + new_height); //keyboard_height_in_cells;
		int need_to_scroll_up = cursor_y - new_height;

		if(need_to_scroll_up > 0)
		{
			struct Plane *plane = txtlib_getBackground(lib, lib->windowBg);
			txtlib_scroll(plane,
				lib->windowX,
				lib->windowY,
				lib->windowX + lib->windowWidth - 1,
				lib->windowY + lib->windowHeight - 1,
				0,
				-need_to_scroll_up);

			lib->cursorY -= need_to_scroll_up;
		}
	}

	lib->windowX = (io->safe.left + 7) / 8;
	lib->windowY = (io->safe.top + 7) / 8;
	lib->windowWidth = io->shown.width / 8 - (io->safe.left + 7) / 8 - (io->safe.right + 7) / 8;
	lib->windowHeight = new_height;
}

void overlay_reset(struct Core *core)
{
	overlay_clear(core);
	core->overlay->textLib.cursorX = core->overlay->textLib.windowX;
	core->overlay->textLib.cursorY = core->overlay->textLib.windowY;
	memset(core->overlay->commandLine, 0, 27);
}

void overlay_updateState(struct Core *core)
{
	if(core->interpreter->state == StatePaused)
	{
		core->overlay->timer = 0;
	}

	if(!core->interpreter->debug)
	{
		core->overlay->textLib.cursorX = core->overlay->textLib.windowX;
		core->overlay->textLib.cursorY = core->overlay->textLib.windowY;
	}
}

void overlay_message(struct Core *core, const char *message)
{
	struct TextLib *lib = &core->overlay->textLib;
	txtlib_setCells(
		lib, 0, lib->windowHeight - 1 + lib->windowY, lib->windowWidth - 1, lib->windowHeight - 1 + lib->windowY, 0);
	txtlib_writeText(lib, message, lib->windowX, lib->windowHeight - 1 + lib->windowY);
	core->overlay->messageTimer = 127;
	machine_suspendEnergySaving(core, 127);
}

void overlay_draw(struct Core *core, bool ingame)
{
	struct TextLib *lib = &core->overlay->textLib;

	if(core->overlay->messageTimer > 0)
	{
		core->overlay->messageTimer--;
		if(core->overlay->messageTimer < 27)
		{
			txtlib_scrollBackground(lib,
				0,
				lib->windowHeight - 1 + lib->windowY,
				lib->windowWidth - 1,
				lib->windowHeight - 1 + lib->windowY,
				-1,
				0);
			txtlib_setCell(lib, lib->windowWidth - 1 + lib->windowX, lib->windowHeight - 1 + lib->windowY, 0);
		}
	}

	if(ingame)
	{
		if(core->interpreter->state == StatePaused)
		{
			if(core->overlay->timer % 40 < 20)
			{
				txtlib_writeText(lib, "_", lib->windowX + lib->cursorX, lib->windowY + lib->cursorY);
			}
			else
			{
				char c[2] = {' ', 0};
				if(lib->cursorX >= 0 && lib->cursorX < 26 && core->overlay->commandLine[lib->cursorX] != 0)
					*c = core->overlay->commandLine[lib->cursorX];
				txtlib_writeText(lib, c, lib->windowX + lib->cursorX, lib->windowY + lib->cursorY);
			}
		}

		if(core->interpreter->debug)
		{
			txtlib_writeText(lib, "CPU", lib->windowWidth - 3 + lib->windowX, lib->windowY);
			int cpuLoad = core->interpreter->cpuLoadDisplay;
			if(cpuLoad < 100)
			{
				txtlib_writeNumber(lib, cpuLoad, 2, lib->windowWidth - 3 + lib->windowX, 1 + lib->windowY);
				txtlib_writeText(lib, "%", lib->windowWidth - 1 + lib->windowX, 1 + lib->windowY);
			}
			else
			{
				txtlib_writeText(lib, "MAX", lib->windowWidth - 3 + lib->windowX, 1 + lib->windowY);
			}

			txtlib_writeText(lib, "   ", lib->windowWidth - 3 + lib->windowX, 2 + lib->windowY);

			txtlib_writeText(lib, "VAR", lib->windowWidth - 3 + lib->windowX, 3 + lib->windowY);
			txtlib_writeNumber(lib, core->interpreter->numSimpleVariables, 3, lib->windowWidth - 3 + lib->windowX, 4 + lib->windowY);

			txtlib_writeText(lib, "   ", lib->windowWidth - 3 + lib->windowX, 5 + lib->windowY);

			txtlib_writeText(lib, "ARR", lib->windowWidth - 3 + lib->windowX, 6 + lib->windowY);
			txtlib_writeNumber(lib, core->interpreter->numArrayVariables, 3, lib->windowWidth - 3 + lib->windowX, 7 + lib->windowY);

		}

		if(core->interpreter->state == StatePaused && core->interpreter->debug)
		{
			overlay_debugger(core);
		}
	}

	core->overlay->timer++;
}

void overlay_clear(struct Core *core)
{
	struct Plane *plane = &core->overlay->plane;
	for(int y = 0; y < PLANE_ROWS; y++)
	{
		for(int x = 0; x < PLANE_COLUMNS; x++)
		{
			struct Cell *cell = &plane->cells[y][x];
			cell->character = 0;
			cell->attr.palette = 0;
			cell->attr.priority = 1;
		}
	}
	core->overlay->messageTimer = 0;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


uint8_t overlayColors[] = {
// gamepads
	0,
	2,
	3,
	4,
// paused text
	0,
	2,
	0,
	0
};

uint8_t overlayCharacters[] = {
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x24,
	0x24,
	0x24,
	0x24,
	0x3C,
	0x24,
	0x3C,
	0xFE,
	0xFE,
	0xFE,
	0xFE,
	0x7E,
	0x00,
	0x00,
	0x00,
	0xFE,
	0x92,
	0x92,
	0xDA,
	0x7E,
	0x00,
	0x00,
	0x00,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xDB,
	0x81,
	0xDB,
	0xDB,
	0x81,
	0xDB,
	0x7E,
	0x1C,
	0x7F,
	0x7F,
	0x7F,
	0x7F,
	0x7F,
	0x7F,
	0x1C,
	0x1C,
	0x77,
	0x41,
	0x47,
	0x71,
	0x41,
	0x77,
	0x1C,
	0xF7,
	0xFF,
	0xFF,
	0xFE,
	0x7F,
	0xFF,
	0xFF,
	0xEF,
	0xF7,
	0x9D,
	0x9B,
	0xF6,
	0x6F,
	0xD9,
	0xB9,
	0xEF,
	0x3E,
	0x7E,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7F,
	0x3E,
	0x62,
	0x4A,
	0xC7,
	0x91,
	0x9B,
	0xC5,
	0x7F,
	0x3C,
	0x3C,
	0x7C,
	0x7C,
	0x78,
	0x00,
	0x00,
	0x00,
	0x3C,
	0x24,
	0x64,
	0x4C,
	0x78,
	0x00,
	0x00,
	0x00,
	0x1E,
	0x3E,
	0x7E,
	0x7C,
	0x7C,
	0x7E,
	0x3E,
	0x1E,
	0x1E,
	0x32,
	0x66,
	0x4C,
	0x4C,
	0x66,
	0x32,
	0x1E,
	0x78,
	0x7C,
	0x7E,
	0x3E,
	0x3E,
	0x7E,
	0x7C,
	0x78,
	0x78,
	0x4C,
	0x66,
	0x32,
	0x32,
	0x66,
	0x4C,
	0x78,
	0x00,
	0x7E,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0x00,
	0x7E,
	0x5A,
	0xE7,
	0x81,
	0xE7,
	0x5A,
	0x7E,
	0x00,
	0x3C,
	0x3C,
	0xFF,
	0xFF,
	0xFF,
	0x3C,
	0x3C,
	0x00,
	0x3C,
	0x24,
	0xE7,
	0x81,
	0xE7,
	0x24,
	0x3C,
	0x00,
	0x00,
	0x00,
	0x3C,
	0x3C,
	0x7C,
	0x7C,
	0x78,
	0x00,
	0x00,
	0x00,
	0x3C,
	0x24,
	0x64,
	0x4C,
	0x78,
	0x00,
	0x00,
	0x00,
	0xFF,
	0xFF,
	0xFF,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0xFF,
	0x81,
	0xFF,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x00,
	0x00,
	0x00,
	0x00,
	0x3C,
	0x24,
	0x24,
	0x3C,
	0x0F,
	0x1F,
	0x3F,
	0x7E,
	0xFC,
	0xF8,
	0xF0,
	0xE0,
	0x0F,
	0x19,
	0x33,
	0x66,
	0xCC,
	0x98,
	0xB0,
	0xE0,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xC3,
	0x99,
	0x91,
	0x89,
	0x99,
	0xC3,
	0x7E,
	0x3C,
	0x7C,
	0x7C,
	0x7C,
	0x3C,
	0xFF,
	0xFF,
	0xFF,
	0x3C,
	0x64,
	0x44,
	0x64,
	0x24,
	0xE7,
	0x81,
	0xFF,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0xC3,
	0x99,
	0xF3,
	0x66,
	0xCF,
	0x81,
	0xFF,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xC3,
	0x99,
	0xF3,
	0xF9,
	0x99,
	0xC3,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x0F,
	0x0F,
	0x0F,
	0xFF,
	0x99,
	0x99,
	0x81,
	0xF9,
	0x09,
	0x09,
	0x0F,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFE,
	0xFF,
	0x81,
	0x9F,
	0x83,
	0xF9,
	0xF9,
	0x83,
	0xFE,
	0x3E,
	0x7E,
	0xFE,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x3E,
	0x62,
	0xCE,
	0x83,
	0x99,
	0x99,
	0xC3,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0x3F,
	0x7E,
	0x7C,
	0x78,
	0x78,
	0xFF,
	0x81,
	0xF9,
	0x33,
	0x66,
	0x4C,
	0x48,
	0x78,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xC3,
	0x99,
	0xC3,
	0x99,
	0x99,
	0xC3,
	0x7E,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xC3,
	0x99,
	0xC1,
	0xF9,
	0x99,
	0xC3,
	0x7E,
	0x00,
	0x00,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x00,
	0x00,
	0x00,
	0x3C,
	0x24,
	0x3C,
	0x24,
	0x3C,
	0x00,
	0x00,
	0x00,
	0x3C,
	0x3C,
	0x3C,
	0x7C,
	0x7C,
	0x78,
	0x00,
	0x00,
	0x3C,
	0x24,
	0x3C,
	0x64,
	0x4C,
	0x78,
	0x00,
	0x1E,
	0x3E,
	0x7E,
	0x7C,
	0x7E,
	0x3E,
	0x1E,
	0x00,
	0x1E,
	0x32,
	0x66,
	0x4C,
	0x66,
	0x32,
	0x1E,
	0x00,
	0x00,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x00,
	0x00,
	0x00,
	0xFF,
	0x81,
	0xFF,
	0x81,
	0xFF,
	0x00,
	0x00,
	0x78,
	0x7C,
	0x7E,
	0x3E,
	0x7E,
	0x7C,
	0x78,
	0x00,
	0x78,
	0x4C,
	0x66,
	0x32,
	0x66,
	0x4C,
	0x78,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0x3E,
	0x3C,
	0x3C,
	0x3C,
	0x7E,
	0xC3,
	0x99,
	0xF3,
	0x26,
	0x3C,
	0x24,
	0x3C,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFE,
	0x7E,
	0x7E,
	0xC3,
	0x99,
	0x91,
	0x91,
	0x9F,
	0xC2,
	0x7E,
	0x3C,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x3C,
	0x66,
	0xC3,
	0x99,
	0x81,
	0x99,
	0x99,
	0xFF,
	0xFE,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFE,
	0xFE,
	0x83,
	0x99,
	0x83,
	0x99,
	0x99,
	0x83,
	0xFE,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xC3,
	0x99,
	0x9F,
	0x9F,
	0x99,
	0xC3,
	0x7E,
	0xFC,
	0xFE,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFE,
	0xFC,
	0xFC,
	0x86,
	0x93,
	0x99,
	0x99,
	0x93,
	0x86,
	0xFC,
	0xFF,
	0xFF,
	0xFF,
	0xFC,
	0xFC,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x81,
	0x9F,
	0x84,
	0x9C,
	0x9F,
	0x81,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFC,
	0xFC,
	0xF0,
	0xF0,
	0xF0,
	0xFF,
	0x81,
	0x9F,
	0x84,
	0x9C,
	0x90,
	0x90,
	0xF0,
	0x7E,
	0xFE,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xC2,
	0x9F,
	0x91,
	0x99,
	0x99,
	0xC3,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x99,
	0x99,
	0x81,
	0x99,
	0x99,
	0x99,
	0xFF,
	0x7E,
	0x7E,
	0x7E,
	0x3C,
	0x3C,
	0x7E,
	0x7E,
	0x7E,
	0x7E,
	0x42,
	0x66,
	0x24,
	0x24,
	0x66,
	0x42,
	0x7E,
	0x3F,
	0x3F,
	0x3F,
	0x0F,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x3F,
	0x21,
	0x39,
	0x09,
	0xF9,
	0x99,
	0xC3,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFE,
	0xFE,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x99,
	0x93,
	0x86,
	0x86,
	0x93,
	0x99,
	0xFF,
	0xF0,
	0xF0,
	0xF0,
	0xF0,
	0xF0,
	0xFF,
	0xFF,
	0xFF,
	0xF0,
	0x90,
	0x90,
	0x90,
	0x90,
	0x9F,
	0x81,
	0xFF,
	0xE7,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xE7,
	0xBD,
	0x99,
	0x81,
	0x81,
	0x99,
	0x99,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x99,
	0x89,
	0x81,
	0x91,
	0x99,
	0x99,
	0xFF,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xC3,
	0x99,
	0x99,
	0x99,
	0x99,
	0xC3,
	0x7E,
	0xFE,
	0xFF,
	0xFF,
	0xFF,
	0xFE,
	0xF0,
	0xF0,
	0xF0,
	0xFE,
	0x83,
	0x99,
	0x83,
	0x9E,
	0x90,
	0x90,
	0xF0,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7F,
	0x7E,
	0xC3,
	0x99,
	0x99,
	0x95,
	0x93,
	0xC1,
	0x7F,
	0xFE,
	0xFF,
	0xFF,
	0xFF,
	0xFE,
	0xFF,
	0xFF,
	0xFF,
	0xFE,
	0x83,
	0x99,
	0x83,
	0x86,
	0x93,
	0x99,
	0xFF,
	0x7F,
	0xFF,
	0xFF,
	0xFF,
	0x7F,
	0xFF,
	0xFF,
	0xFE,
	0x7F,
	0xC1,
	0x9F,
	0xC3,
	0x79,
	0xF9,
	0x83,
	0xFE,
	0xFF,
	0xFF,
	0xFF,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0x3C,
	0xFF,
	0x81,
	0xE7,
	0x24,
	0x24,
	0x24,
	0x24,
	0x3C,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0xFF,
	0x99,
	0x99,
	0x99,
	0x99,
	0x99,
	0xC3,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x3C,
	0xFF,
	0x99,
	0x99,
	0x99,
	0x99,
	0xC3,
	0x66,
	0x3C,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xE7,
	0xFF,
	0x99,
	0x99,
	0x81,
	0x81,
	0x99,
	0xBD,
	0xE7,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x99,
	0xC3,
	0x66,
	0xC3,
	0x99,
	0x99,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x3C,
	0x3C,
	0x3C,
	0xFF,
	0x99,
	0x99,
	0xC3,
	0x66,
	0x24,
	0x24,
	0x3C,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0xFC,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x81,
	0xF3,
	0x66,
	0xCC,
	0x9F,
	0x81,
	0xFF,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xC3,
	0x99,
	0xA5,
	0xBD,
	0xA5,
	0xC3,
	0x7E,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x7E,
	0xC3,
	0xA1,
	0xB9,
	0xA5,
	0xB9,
	0xC3,
	0x7E,
	0x3C,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0xFF,
	0x7E,
	0x3C,
	0x3C,
	0x66,
	0xE7,
	0x81,
	0x81,
	0xE7,
	0x66,
	0x3C,
	0x3C,
	0x7E,
	0xFF,
	0xFF,
	0xFF,
	0x00,
	0x00,
	0x00,
	0x3C,
	0x66,
	0xC3,
	0x99,
	0xFF,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0xFF,
	0xFF,
	0xFF,
	0x00,
	0x00,
	0x00,
	0x00,
	0x00,
	0xFF,
	0x81,
	0xFF,
};
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

bool fake_shown = false, fake_safe = false;
int fake_width = 180, fake_height = 180, fake_left = 7, fake_right = 7, fake_top = 21, fake_bottom = 13;

void new_line(struct Core *core)
{
	struct TextLib *lib = &core->overlay->textLib;

	lib->cursorX = 0;
	lib->cursorY++;
	txtlib_scrollWindowIfNeeded(lib);
}

void print_value(struct Core *core, enum ValueType type, union Value *value)
{
	if(type == ValueTypeFloat && value)
	{
		char buffer[20];
		snprintf(buffer, 20, "  %0.10g", value->floatValue);
		txtlib_printText(&core->overlay->textLib, buffer);
		new_line(core);
	}
	else if(type == ValueTypeString && value)
	{
		txtlib_printText(&core->overlay->textLib, "  \"");
		txtlib_printText(&core->overlay->textLib, value->stringValue->chars);
		txtlib_printText(&core->overlay->textLib, "\"");
		new_line(core);
	}
	else
	{
		txtlib_printText(&core->overlay->textLib, "  variable not found");
		new_line(core);
	}
}

void set_value(struct Core *core, enum ValueType type, union Value *value, enum TokenType newType, float newFloat, struct RCString *newString)
{
	// NOTE: value and newValue are alreay tested before arriving here
	if(newType == TokenFloat && type == ValueTypeFloat)
	{
		value->floatValue = newFloat;
	}
	else if(newType == TokenString && type == ValueTypeString)
	{
		if(value->stringValue)
			rcstring_release(value->stringValue);
		value->stringValue = newString;
	}
	else
	{
		txtlib_printText(&core->overlay->textLib, "  type mismatch");
		new_line(core);
		return;
	}
}

void print_command_line(struct Core *core)
{
	struct TextLib *lib = &core->overlay->textLib;
	struct Overlay *overlay = core->overlay;

	int w = lib->windowWidth - 1;
	char buffer[27];
	strncpy(buffer, overlay->commandLine, w);
	buffer[w] = 0;

	txtlib_setCells(lib, 0, lib->windowY + lib->cursorY, 27, lib->windowY + lib->cursorY, 0);
	txtlib_writeText(lib, buffer, lib->windowX, lib->windowY + lib->cursorY);
}

struct SimpleVariable *get_simple_var(struct Core *core, const char *looking_name)
{
	struct Tokenizer *tokenizer = &core->interpreter->tokenizer;
	for(int i = 0; i < MAX_SYMBOLS && tokenizer->symbols[i].name[0] != 0; i++)
		if(strcmp(looking_name, tokenizer->symbols[i].name) == 0)
			return var_getSimpleVariable(core->interpreter, i, core->interpreter->subLevel);
	return NULL;
}

struct ArrayVariable *get_array_var(struct Core *core, const char *looking_name)
{
	struct Tokenizer *tokenizer = &core->interpreter->tokenizer;
	for(int i = 0; i < MAX_SYMBOLS && tokenizer->symbols[i].name[0] != 0; i++)
		if(strcmp(looking_name, tokenizer->symbols[i].name) == 0)
			return var_getArrayVariable(core->interpreter, i, core->interpreter->subLevel);
	return NULL;
}

int get_address(struct Core *core, struct Token *t)
{
	if(t->type != TokenFloat)
	{
		txtlib_printText(&core->overlay->textLib, "  syntax error");
		new_line(core);
		return -1;
	}
	int address = (int)t->floatValue;
	if(address < 0 || address >= 0x10000)
	{
		txtlib_printText(&core->overlay->textLib, "  out of bounds");
		new_line(core);
		return -1;
	}
	return address;
}

static void print_float(struct Core *core, union Value value)
{
	print_value(core, ValueTypeFloat, &value);
	struct RCString *rcstring = rcstring_new(NULL, 16);
	if(rcstring)
	{
		int width = 0;
		int x = value.floatValue;
		if(x < 0)
		{
			long int i = pow(16, width > 0 ? width : 16) - 1;
			x = (unsigned int)x & i;
		}
		snprintf(rcstring->chars, 17, "%0*X", width, x);
		txtlib_printText(&core->overlay->textLib, "  $");
		txtlib_printText(&core->overlay->textLib, rcstring->chars);
		new_line(core);
		rcstring_release(rcstring);
	}
}

static void print_line_of_code(struct Core *core, int sourcePosition, const char cursor)
{
	int w = core->overlay->textLib.windowWidth - 1;
	const char *line = lineString(core->interpreter->sourceCode, sourcePosition);
	if(line)
	{
		char buffer[27];
		sprintf(buffer, "%c ", cursor);
		strncpy(buffer + 2, line, w - 2);
		buffer[26] = 0;
		txtlib_printText(&core->overlay->textLib, buffer);
		txtlib_printText(&core->overlay->textLib, "\n");
		free((void *)line);
	}
}

static void print_code(struct Core *core)
{
	struct Interpreter *interpreter = core->interpreter;
	struct Token *pc = interpreter->pc;
	const char *sourceCode = interpreter->sourceCode;
	struct TextLib *textLib = &core->overlay->textLib;

	if(pc->type == TokenUndefined)
		return;

	int next = pc->sourcePosition;

	// make sure the first line do not start by a \n
	while(sourceCode[next] == '\n')
		++next;

	int last = next - 1, prev = -1;

	// reverse skip whitespace
	while(sourceCode[last] == '\n' || sourceCode[last] == ' ')
		--last;

	// look up for previous line
	while(last > 0 && sourceCode[last - 1] != '\n')
		--last;

	// there is more line above
	if(last > 0)
	{
		prev = last - 1;
		while(sourceCode[prev] == '\n' || sourceCode[prev] == ' ')
			--prev;
		while(prev > 0 && sourceCode[prev - 1] != '\n')
			--prev;
	}

	if(prev >= 0)
		print_line_of_code(core, prev, ' ');
	if(last >= 0 && sourceCode[last] != '\0')
		print_line_of_code(core, last, '>');
	if(next >= 0 && sourceCode[next] != '\0')
		print_line_of_code(core, next, ' ');

	txtlib_printText(textLib, "\n");
}

static bool autoNext = false;

static void process_command_line(struct Core *core)
{
	struct Tokenizer toks;
	struct CoreError err;
	memset(&toks, 0, sizeof(struct Tokenizer));

	err = tok_tokenizeUppercaseProgram(&toks, core->overlay->commandLine);

	size_t i = 0;
	struct Token *t;
	if(err.code == ErrorNone && toks.numTokens > 0)
	{
		t = &toks.tokens[i++];
		if(t->type == TokenEol)
		{
			return;
		}
		else if(t->type == TokenIdentifier || t->type == TokenStringIdentifier)
		{
			t = &toks.tokens[i++];
			struct SimpleVariable *simple = get_simple_var(core, toks.symbols[0].name);
			struct ArrayVariable *array = get_array_var(core, toks.symbols[0].name);
			if(!simple && !array)
				print_value(core, ValueTypeNull, &simple->v);
			// read simple variable
			else if(simple && t->type == TokenEol)
			{
				if(simple->type == ValueTypeFloat)
					print_float(core, simple->v);
				else
					print_value(core, simple->type, &simple->v);
			}
			// write simple variable
			else if(simple && t->type == TokenEq)
			{
				t = &toks.tokens[i++];
				set_value(core, simple->type, &simple->v, t->type, t->floatValue, t->stringValue);
			}
			else if(array && t->type == TokenEol)
			{
				// TODO: what to do here?
			}
			else if(array && t->type == TokenBracketOpen)
			{
				t = &toks.tokens[i++];
				int indices[MAX_ARRAY_DIMENSIONS], dimensions = 0;
				while(t->type != TokenBracketClose && t->type != TokenEol && t->type != TokenEq &&
				      dimensions < MAX_ARRAY_DIMENSIONS)
				{
					if(t->type == TokenFloat)
					{
						if(t->floatValue < 0 || t->floatValue >= array->dimensionSizes[dimensions])
						{
							txtlib_printText(&core->overlay->textLib, "  out of bounds");
							new_line(core);
							return;
						}
						indices[dimensions++] = t->floatValue;
						t = &toks.tokens[i++];
					}
					else
					{
						txtlib_printText(&core->overlay->textLib, "  syntax error");
						new_line(core);
						return;
					}
					if(t->type != TokenComma && t->type != TokenBracketClose)
					{
						txtlib_printText(&core->overlay->textLib, "  syntax error");
						new_line(core);
						return;
					}
					t = &toks.tokens[i++];
				}
				if(dimensions != array->numDimensions)
				{
					txtlib_printText(&core->overlay->textLib, "  wrong dimensions");
					new_line(core);
					return;
				}
				union Value *value = var_getArrayValue(core->interpreter, array, &indices[0]);
				// read array item
				if(t->type == TokenEol)
				{
					if(array->type == ValueTypeFloat)
						print_float(core, *value);
					else
						print_value(core, array->type, value);
				}
				// write array item
				else if(t->type == TokenEq)
				{
					t = &toks.tokens[i++];
					set_value(core, array->type, value, t->type, t->floatValue, t->stringValue);
				}
			}
		}

		// resume execution
		else if(t->type == TokenPAUSE)
		{
			overlay_clear(core);
			core->overlay->textLib.cursorX = 0;
			core->overlay->textLib.cursorY = 0;
			core->interpreter->state = StateEvaluate;

			struct ControlsInfo info = {0};
			info.keyboardMode = KeyboardModeOff;
#if SIMULATED_KEYBOARD
			core->interpreter->simulatedKeyboardOn = false;
			core->machine->ioRegisters.keyboardHeight = 0;
#endif
			core->delegate->controlsDidChange(core->delegate->context, info);
		}

		// clear screen
		else if(t->type == TokenCLS)
		{
			overlay_clear(core);
			core->overlay->textLib.cursorX = 0;
			core->overlay->textLib.cursorY = 0;
		}

		// resume execution until next WAIT
		else if(t->type == TokenWAIT)
		{
			core->interpreter->pauseAtWait = true;
			core->interpreter->state = StateEvaluate;
		}

		// list variables
		else if(t->type == TokenDIM)
		{
			char filter[SYMBOL_NAME_SIZE + 2] = "*";
			int pagination = 0;
			t = &toks.tokens[i++];
			if(t->type == TokenIdentifier || t->type == TokenStringIdentifier)
			{
				strcat(filter, toks.symbols[t->symbolIndex].name);
				strcat(filter, "*");
				t = &toks.tokens[i++];
			}
			if(t->type == TokenFloat && t->floatValue >= 1)
				pagination = (int)t->floatValue;
			struct Tokenizer *tokenizer = &core->interpreter->tokenizer;
			int canPrint = (core->overlay->textLib.windowHeight - 3);
			int printed = 0;
			// TODO: get shown.h and safe.top and keyboard.height
			for(int i = 0; i < MAX_SYMBOLS && tokenizer->symbols[i].name[0] != 0; i++)
			{
				struct SimpleVariable *simple =
					var_getSimpleVariable(core->interpreter, i, core->interpreter->subLevel);
				struct ArrayVariable *array = var_getArrayVariable(core->interpreter, i, core->interpreter->subLevel);
				if(!simple && !array)
					continue;
				else if(pagination == 0 && printed >= canPrint)
				{
					txtlib_printText(&core->overlay->textLib, "  ...");
					new_line(core);
					break;
				}
				else if(pagination > 0 && printed < canPrint)
					printed++;
				else if(pagination > 0)
				{
					pagination--;
					printed = 0;
				}
				if(simple && pagination == 0 && sl_globmatch(tokenizer->symbols[i].name, filter) > 0)
				{
					txtlib_printText(&core->overlay->textLib, "  ");
					txtlib_printText(&core->overlay->textLib, tokenizer->symbols[i].name);
					new_line(core);
					printed++;
				}
				else if(array && pagination == 0 && sl_globmatch(tokenizer->symbols[i].name, filter) > 0)
				{
					txtlib_printText(&core->overlay->textLib, "  ");
					txtlib_printText(&core->overlay->textLib, tokenizer->symbols[i].name);
					for(int j = 0; j < array->numDimensions; j++)
					{
						char buffer[20];
						snprintf(buffer, 20, ",%d", array->dimensionSizes[j] - 1);
						if(j == 0)
							buffer[0] = '(';
						txtlib_printText(&core->overlay->textLib, buffer);
					}
					txtlib_printText(&core->overlay->textLib, ")");
					new_line(core);
					printed++;
				}
			}
		}

		else if(t->type == TokenFloat)
		{
			int address = (int)t->floatValue;
			if(address < 0 || address >= 0x10000)
			{
				txtlib_printText(&core->overlay->textLib, "  out of bounds");
				new_line(core);
				return;
			}
			t = &toks.tokens[i++];
			// read memory
			if(t->type == TokenEol)
			{
				int peek = machine_peek(core, address);
				if(peek == -1)
				{
					txtlib_printText(&core->overlay->textLib, "  illegal memory access");
					new_line(core);
					return;
				}
				struct TypedValue value;
				value.type = ValueTypeFloat;
				value.v.floatValue = peek;
				print_float(core, value.v);
			}
			// write memory
			else if(t->type == TokenEq)
			{
				t = &toks.tokens[i++];
				if(t->type != TokenFloat)
				{
					txtlib_printText(&core->overlay->textLib, "  syntax error");
					new_line(core);
					return;
				}
				int poke = machine_poke(core, address, (int)t->floatValue);
				if(!poke)
				{
					txtlib_printText(&core->overlay->textLib, "  illegal memory access");
					new_line(core);
					return;
				}
			}
		}

		// show stack trace
		else if(t->type == TokenTRACE)
		{
			char buffer[20];
			int number = lineNumber(core->interpreter->sourceCode, core->interpreter->pc->sourcePosition) - 1;
			sprintf(buffer, "  %d", number);
			txtlib_printText(&core->overlay->textLib, buffer);
			new_line(core);
			char name[SYMBOL_NAME_SIZE];
			for(int i = 0; i < core->interpreter->numLabelStackItems; ++i)
			{
				lab_getStackItemName(core->interpreter, &core->interpreter->labelStackItems[i], name, sizeof(name));
				txtlib_printText(&core->overlay->textLib, "  ");
				txtlib_printText(&core->overlay->textLib, name);
				new_line(core);
			}
			new_line(core);
		}

		// fake shown
		else if(t->type == TokenSHOWNW || t->type == TokenSHOWNH)
		{
			t = &toks.tokens[i++];
			fake_shown = false;
			if(t->type == TokenFloat)
			{
				int w = (int)t->floatValue;
				fake_width = (w < 120) ? 120 : (w > SCREEN_WIDTH) ? SCREEN_WIDTH : w;
				t = &toks.tokens[i++];
				if(t->type == TokenFloat)
				{
					int h = (int)t->floatValue;
					fake_height = (h < 120) ? 120 : (h > SCREEN_HEIGHT) ? SCREEN_HEIGHT : h;
					fake_shown = true;
				}
			}
		}

		// fake safe
		else if(t->type == TokenSAFEL || t->type == TokenSAFET || t->type == TokenSAFER || t->type == TokenSAFEB)
		{
			t = &toks.tokens[i++];
			fake_safe = false;
			if(t->type == TokenFloat)
			{
				int l = (int)t->floatValue;
				fake_left = (l < 0) ? 0 : (l > 40) ? 40 : l;
				t = &toks.tokens[i++];
				if(t->type == TokenFloat)
				{
					int r = (int)t->floatValue;
					fake_right = (r < 0) ? 0 : (r > 40) ? 40 : r;
					t = &toks.tokens[i++];
					if(t->type == TokenFloat)
					{
						int p = (int)t->floatValue;
						fake_top = (p < 0) ? 0 : (p > 40) ? 40 : p;
						t = &toks.tokens[i++];
						if(t->type == TokenFloat)
						{
							int b = (int)t->floatValue;
							fake_bottom = (b < 0) ? 0 : (b > 40) ? 40 : b;
							fake_safe = true;
						}
					}
				}
			}
		}

		// track memory access
		else if(t->type == TokenTRACK)
		{
			t = &toks.tokens[i++];
			struct Token *addrToken;
			if(t->type == TokenPEEK)
				addrToken = &toks.tokens[i++];
			else if(t->type == TokenPOKE)
				addrToken = &toks.tokens[i++];
			else
			{
				txtlib_printText(&core->overlay->textLib, "  syntax error");
				new_line(core);
				return;
			}
			if(addrToken->type != TokenFloat)
			{
				txtlib_printText(&core->overlay->textLib, "  syntax error");
				new_line(core);
				return;
			}
			int address = (int)addrToken->floatValue;
			if(address < 0 || address >= 0x10000)
			{
				txtlib_printText(&core->overlay->textLib, "  out of bounds");
				new_line(core);
				return;
			}
			machine_trackMemory(
				core, address, t->type == TokenPEEK ? true : false, t->type == TokenPOKE ? true : false);
		}

		// execute next line of code
		else if(t->type == TokenNEXT)
		{
			enum ErrorCode errorCode = ErrorNone;
			errorCode = itp_evaluateCommand(core);

			if(errorCode != ErrorNone)
			{
				itp_endProgram(core);
				delegate_interpreterDidFail(
					core, err_makeCoreError(errorCode, core->interpreter->pc->sourcePosition, -1));
			}
			else
			{
				print_code(core);
				autoNext = true;
			}
		}

		else if(t->type == TokenGOTO || t->type == TokenGOSUB)
		{
			struct Token *cmdToken = t;
			t = &toks.tokens[i++];
			if(t->type == TokenON || t->type == TokenOFF)
			{
				if(cmdToken->type == TokenGOTO)
				{
					core->interpreter->logGoto = t->type == TokenON;
					txtlib_printText(&core->overlay->textLib, "  log goto ");
				}
				else if(cmdToken->type == TokenGOSUB)
				{
					core->interpreter->logGosub = t->type == TokenON;
					txtlib_printText(&core->overlay->textLib, "  log gosub ");
				}
				txtlib_printText(&core->overlay->textLib, (t->type == TokenON) ? "on" : "off");
				new_line(core);
			}
			else
			{
				txtlib_printText(&core->overlay->textLib, "  syntax error");
				new_line(core);
				return;
			}
		}

		else
		{
			txtlib_printText(&core->overlay->textLib, "  unsupported keyword");
			new_line(core);
			return;
		}
	}
}

void trigger_debugger(struct Core *core)
{
	core->interpreter->debug = true;
	core->interpreter->state = StatePaused;
	// overlay_updateState(core);
	core->machine->ioRegisters.key = 0;
	struct TextLib *lib = &core->overlay->textLib;
	txtlib_printText(lib, "\nDebugger\n");
	txtlib_printText(lib, "========\n\n");
	txtlib_printText(lib, "  'PAUSE' to resume\n\n");
	txtlib_printText(lib, "LINE  CODE\n");
	txtlib_printText(lib, "\n");
	print_code(core);
}

void overlay_debugger(struct Core *core)
{
	struct TextLib *lib = &core->overlay->textLib;
	struct Overlay *overlay = core->overlay;

	struct ControlsInfo info = {0};
	info.keyboardMode = KeyboardModeOn;
#ifdef SIMULATED_KEYBOARD
	core->interpreter->simulatedKeyboardOn = true;
	core->machine->ioRegisters.keyboardHeight = 154;
#endif
	core->delegate->controlsDidChange(core->delegate->context, info);

	if(autoNext)
	{
		autoNext = false;
		strncpy(overlay->commandLine, "NEXT", 4);
		lib->cursorX = 4;
		print_command_line(core);
	}

	char key = core->machine->ioRegisters.key;
	if(key && lib->cursorX < 27)
	{
		core->machine->ioRegisters.key = 0;

		if(key == CoreInputKeyBackspace)
		{
			if(lib->cursorX > 0 && strlen(overlay->commandLine) > 0)
			{
				// move chars after the cursor one position to the left
				memmove(overlay->commandLine + lib->cursorX - 1,
					overlay->commandLine + lib->cursorX,
					strlen(overlay->commandLine) - lib->cursorX + 1);
				lib->cursorX--;
				print_command_line(core);
			}
		}
		else if(key == CoreInputKeyDelete)
		{
			if(strlen(overlay->commandLine) - lib->cursorX > 0)
			{
				// move chars after the cursor one position to the left
				memmove(overlay->commandLine + lib->cursorX,
					overlay->commandLine + lib->cursorX + 1,
					strlen(overlay->commandLine) - lib->cursorX);
				print_command_line(core);
			}
		}
		else if(key == CoreInputKeyLeft)
		{
			if(lib->cursorX > 0)
			{
				lib->cursorX--;
				print_command_line(core);
			}
		}
		else if(key == CoreInputKeyRight)
		{
			if(lib->cursorX < 26 && lib->cursorX < strlen(overlay->commandLine))
			{
				lib->cursorX++;
				print_command_line(core);
			}
		}
		else if(key == CoreInputKeyReturn)
		{
			if(strlen(overlay->commandLine) > 0)
			{
				print_command_line(core);
				new_line(core);
				strcpy(overlay->previousCommandLine[overlay->previouscommandLineWriteIndex++], overlay->commandLine);
				if(overlay->previouscommandLineWriteIndex >= 9)
					overlay->previouscommandLineWriteIndex = 0;
				overlay->previouscommandLineReadIndex = overlay->previouscommandLineWriteIndex;
				process_command_line(core);
				memset(core->overlay->commandLine, 0, 27);
			}
		}
		else if(key == CoreInputKeyUp)
		{
			if(strlen(overlay->previousCommandLine[(overlay->previouscommandLineReadIndex + 9 - 1) % 9]) > 0)
			{
				overlay->previouscommandLineReadIndex = (overlay->previouscommandLineReadIndex + 9 - 1) % 9;
				strcpy(overlay->commandLine, overlay->previousCommandLine[overlay->previouscommandLineReadIndex]);
				lib->cursorX = (int)strlen(overlay->commandLine);
				print_command_line(core);
			}
		}
		else if(key == CoreInputKeyDown)
		{
			if(strlen(overlay->previousCommandLine[(overlay->previouscommandLineReadIndex + 1) % 9]) > 0)
			{
				overlay->previouscommandLineReadIndex = (overlay->previouscommandLineReadIndex + 1) % 9;
				strcpy(overlay->commandLine, overlay->previousCommandLine[overlay->previouscommandLineReadIndex]);
				lib->cursorX = (int)strlen(overlay->commandLine);
				print_command_line(core);
			}
		}
		else
		{
			// insert char into the command line buffer
			if(lib->cursorX < 26)
			{
				char tmp[27];
				strncpy(tmp, overlay->commandLine, 27);
				memcpy(overlay->commandLine + lib->cursorX + 1, tmp + lib->cursorX, strlen(tmp) - lib->cursorX);
				overlay->commandLine[lib->cursorX++] = key;
				print_command_line(core);
			}
		}
	}
}

void log_goto(struct Core *core, int symbolIndex)
{
	struct TextLib *lib = &core->overlay->textLib;
	struct Tokenizer *tokenizer = &core->interpreter->tokenizer;
	txtlib_printText(lib, "goto ");
	txtlib_printText(lib, tokenizer->symbols[symbolIndex].name);
	new_line(core);
}

void log_gosub(struct Core *core, int symbolIndex)
{
	struct TextLib *lib = &core->overlay->textLib;
	struct Tokenizer *tokenizer = &core->interpreter->tokenizer;
	txtlib_printText(lib, "gosub ");
	txtlib_printText(lib, tokenizer->symbols[symbolIndex].name);
	new_line(core);
}

void log_return(struct Core *core, bool clear)
{
	struct TextLib *lib = &core->overlay->textLib;
	txtlib_printText(lib, "return");
	if(clear)
		txtlib_printText(lib, "and clear stack");
	new_line(core);
}
/*
 * PCG Random Number Generation for C.
 *
 * Copyright 2014 Melissa O'Neill <oneill@pcg-random.org>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * For additional information about the PCG random number generation scheme,
 * including its license and other licensing options, visit
 *
 *       http://www.pcg-random.org
 */

/*
 * This code is derived from the full C implementation, which is in turn
 * derived from the canonical C++ PCG implementation. The C++ version
 * has many additional features and is preferable if you can use C++ in
 * your project.
 */


// state for global RNGs

static pcg32_random_t pcg32_global = PCG32_INITIALIZER;

// pcg32_srandom(initstate, initseq)
// pcg32_srandom_r(rng, initstate, initseq):
//     Seed the rng.  Specified in two parts, state initializer and a
//     sequence selection constant (a.k.a. stream id)

void pcg32_srandom_r(pcg32_random_t *rng, uint64_t initstate, uint64_t initseq)
{
	rng->state = 0U;
	rng->inc = (initseq << 1u) | 1u;
	pcg32_random_r(rng);
	rng->state += initstate;
	pcg32_random_r(rng);
}

void pcg32_srandom(uint64_t seed, uint64_t seq)
{
	pcg32_srandom_r(&pcg32_global, seed, seq);
}

// pcg32_random()
// pcg32_random_r(rng)
//     Generate a uniformly distributed 32-bit random number

uint32_t pcg32_random_r(pcg32_random_t *rng)
{
	uint64_t oldstate = rng->state;
	rng->state = oldstate * 6364136223846793005ULL + rng->inc;
	uint32_t xorshifted = (uint32_t)(((oldstate >> 18u) ^ oldstate) >> 27u);
	uint32_t rot = oldstate >> 59u;
	return (xorshifted >> rot) | (xorshifted << ((-rot) & 31));
}

uint32_t pcg32_random(void)
{
	return pcg32_random_r(&pcg32_global);
}

// pcg32_boundedrand(bound):
// pcg32_boundedrand_r(rng, bound):
//     Generate a uniformly distributed number, r, where 0 <= r < bound

uint32_t pcg32_boundedrand_r(pcg32_random_t *rng, uint32_t bound)
{
	// To avoid bias, we need to make the range of the RNG a multiple of
	// bound, which we do by dropping output less than a threshold.
	// A naive scheme to calculate the threshold would be to do
	//
	//     uint32_t threshold = 0x100000000ull % bound;
	//
	// but 64-bit div/mod is slower than 32-bit div/mod (especially on
	// 32-bit platforms).  In essence, we do
	//
	//     uint32_t threshold = (0x100000000ull-bound) % bound;
	//
	// because this version will calculate the same modulus, but the LHS
	// value is less than 2^32.

	uint32_t threshold = -bound % bound;

	// Uniformity guarantees that this loop will terminate.  In practice, it
	// should usually terminate quickly; on average (assuming all bounds are
	// equally likely), 82.25% of the time, we can expect it to require just
	// one iteration.  In the worst case, someone passes a bound of 2^31 + 1
	// (i.e., 2147483649), which invalidates almost 50% of the range.  In
	// practice, bounds are typically small and only a tiny amount of the range
	// is eliminated.
	for(;;)
	{
		uint32_t r = pcg32_random_r(rng);
		if(r >= threshold)
			return r % bound;
	}
}

uint32_t pcg32_boundedrand(uint32_t bound)
{
	return pcg32_boundedrand_r(&pcg32_global, bound);
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


#if DEV_MENU

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// pixels of vertical movement before a press turns into a scroll
#define DEV_DRAG_THRESHOLD 4.0f

// widest "[KEY] LABEL" in devShortcuts, plus one space
#define DEV_SHORTCUT_WIDTH 15

extern struct CoreInput coreInput;

struct DevShortcut
{
	const char *key;
	const char *label; // NULL for the debug toggle, whose label carries its state
};

// Keep in sync with the dev menu shortcut block in main.c update().
static const struct DevShortcut devShortcuts[] = {
	{"ESC", "RUN"},
	{"R", "RELOAD"},
	{"D", NULL},
	{"E", "EJECT"},
	{"S", "SCREENSHOT"},
	{"T", "THUMBNAIL"},
	{"+/-", "VOLUME"},
};

static void dev_draw(struct DevMenu *devMenu);
static void dev_setScroll(struct DevMenu *devMenu, int scrollY);
static void dev_clearPersistentRam(void);

void dev_init(struct DevMenu *devMenu, struct Runner *runner, struct Settings *settings)
{
	memset(devMenu, 0, sizeof(struct DevMenu));
	devMenu->runner = runner;
	devMenu->settings = settings;
	devMenu->pressedItem = -1;
}

// ================ Drawing helpers ================

// txtlib wraps coordinates around the 64x64 plane instead of clipping, so every
// string has to be truncated to the space it is given.
static void dev_write(struct DevMenu *devMenu, const char *text, int x, int y, int maxX)
{
	char buffer[PLANE_COLUMNS + 1];
	int max = maxX - x + 1;

	if(max <= 0)
	{
		return;
	}
	if(max > PLANE_COLUMNS)
	{
		max = PLANE_COLUMNS;
	}
	strncpy(buffer, text, max);
	buffer[max] = 0;
	txtlib_writeText(&devMenu->textLib, buffer, x, y);
}

// paints a whole row in the current palette, so a differently-papered palette
// reads as a band instead of colouring only the glyph cells
static void dev_fillRow(struct DevMenu *devMenu, int y, int fromX, int toX)
{
	txtlib_setCells(&devMenu->textLib, fromX, y, toX, y, DEV_FONT_OFFSET);
}

static void dev_writeRight(struct DevMenu *devMenu, const char *text, int minX, int y, int rightX)
{
	int x = rightX - (int)strlen(text) + 1;

	if(x < minX)
	{
		x = minX;
	}
	dev_write(devMenu, text, x, y, rightX);
}

// word wraps text into x..maxX, returns the number of rows used (at least one).
// bandFromX > bandToX skips the row banding, see dev_fillRow.
static int dev_writeWrapped(struct DevMenu *devMenu, const char *text, int x, int y, int maxX, int bandFromX, int bandToX)
{
	int width = maxX - x + 1;
	int rows = 0;

	if(width <= 0)
	{
		return 0;
	}
	while(*text)
	{
		int take = 0, lastSpace = -1;
		while(text[take] && take < width)
		{
			if(text[take] == ' ')
			{
				lastSpace = take;
			}
			take++;
		}
		if(text[take] && lastSpace > 0)
		{
			take = lastSpace;
		}
		{
			char buffer[PLANE_COLUMNS + 1];
			if(bandFromX <= bandToX)
			{
				dev_fillRow(devMenu, y + rows, bandFromX, bandToX);
			}
			strncpy(buffer, text, take);
			buffer[take] = 0;
			txtlib_writeText(&devMenu->textLib, buffer, x, y + rows);
		}
		rows++;
		text += take;
		while(*text == ' ')
		{
			text++;
		}
	}
	return rows > 0 ? rows : 1;
}

static void dev_addItem(struct DevMenu *devMenu, enum DevItemType type, int index, int fromX, int toX, int row, int height, int palette)
{
	struct DevItem *item;

	if(devMenu->numItems >= (int)(sizeof(devMenu->items) / sizeof(devMenu->items[0])))
	{
		return;
	}
	item = &devMenu->items[devMenu->numItems++];
	item->type = type;
	item->index = index;
	item->fromX = fromX;
	item->toX = toX;
	item->row = row;
	item->height = height;
	item->palette = palette;
}

// Three lines of source around sourcePosition, the offending one marked with ">".
// Same idea as print_code in backend.core/overlay/overlay_debugger.c, but anchored
// on a compile error instead of the interpreter's program counter.
static int dev_drawCodeExtract(struct DevMenu *devMenu, int sourcePosition, int x, int y, int maxX)
{
	const char *source = devMenu->runner->core->interpreter->sourceCode;
	int positions[3];
	int pos, i;

	if(!source)
	{
		return y;
	}

	pos = sourcePosition;
	if(pos > 0 && (source[pos] == 0 || source[pos] == '\n'))
	{
		pos--;
	}
	while(pos > 0 && source[pos - 1] != '\n')
	{
		pos--;
	}

	// the line before, the offending line, the line after
	positions[1] = pos;
	positions[0] = -1;
	positions[2] = -1;
	if(pos > 0)
	{
		int prev = pos - 1;
		while(prev > 0 && source[prev - 1] != '\n')
		{
			prev--;
		}
		positions[0] = prev;
	}
	{
		int next = pos;
		while(source[next] != 0 && source[next] != '\n')
		{
			next++;
		}
		if(source[next] == '\n' && source[next + 1] != 0)
		{
			positions[2] = next + 1;
		}
	}

	for(i = 0; i < 3; i++)
	{
		const char *line;

		if(positions[i] < 0)
		{
			continue;
		}
		line = lineString(source, positions[i]);
		if(!line)
		{
			continue;
		}
		{
			char buffer[PLANE_COLUMNS + 1];
			devMenu->textLib.charAttr.palette = (i == 1) ? DEV_PAL_WARNING : DEV_PAL_BODY;
			if(i == 1)
			{
				dev_fillRow(devMenu, y, x, maxX);
			}
			snprintf(buffer,
				sizeof(buffer),
				"%c%4d %s",
				(i == 1) ? '>' : ' ',
				lineNumber(source, positions[i]),
				line);
			dev_write(devMenu, buffer, x, y, maxX);
		}
		free((void *)line);
		y++;
	}
	return y;
}

// ================ Layout ================

static void dev_draw(struct DevMenu *devMenu)
{
	struct Core *core = devMenu->runner->core;
	struct TextLib *textLib = &devMenu->textLib;
	struct IORegisters *io = &core->machine->ioRegisters;
	char info[PLANE_COLUMNS + 1];
	int shownWidth = io->shown.width ? io->shown.width : SCREEN_WIDTH;
	int x0 = (io->safe.left + 7) / 8;
	int y0 = (io->safe.top + 7) / 8;
	int x1 = shownWidth / 8 - (io->safe.right + 7) / 8 - 1;
	int row, i, perLine;

	if(x1 > PLANE_COLUMNS - 1)
	{
		x1 = PLANE_COLUMNS - 1;
	}
	if(x1 < x0 + 7)
	{
		// never lay out narrower than 8 cells, rather let it clip
		x1 = x0 + 7;
	}

	devMenu->numItems = 0;
	devMenu->lastShownWidth = io->shown.width;
	devMenu->lastShownHeight = io->shown.height;
	devMenu->lastSafeLeft = io->safe.left;
	devMenu->lastSafeTop = io->safe.top;
	devMenu->lastSafeRight = io->safe.right;
	devMenu->lastSafeBottom = io->safe.bottom;

	// paper over the whole plane height, so scrolling past the content still
	// shows the page and not the transparent border colour
	txtlib_clearBackground(textLib, 0);
	textLib->charAttr.palette = DEV_PAL_BODY;
	txtlib_setCells(textLib, x0, y0, x1, PLANE_ROWS - 1, DEV_FONT_OFFSET);

	row = y0;

	// ---- compile error ----
	if(devMenu->lastError.code != ErrorNone)
	{
		textLib->charAttr.palette = DEV_PAL_ERROR;
		row += dev_writeWrapped(devMenu, err_getString(devMenu->lastError.code), x0, row, x1, x0, x1);
		if(devMenu->lastError.sourcePosition >= 0)
		{
			row = dev_drawCodeExtract(devMenu, devMenu->lastError.sourcePosition, x0, row, x1);
		}
		row++;
	}

	// ---- program info ----
	devMenu->titleRow = row;
	if(devMenu->dropZone == DevDropZoneMainProgram)
	{
		textLib->charAttr.palette = DEV_PAL_WARNING;
		dev_fillRow(devMenu, row, x0, x1);
		dev_write(devMenu, "DROP TO RUN IT", x0, row, x1);
	}
	else
	{
		textLib->charAttr.palette = DEV_PAL_TITLE;
		dev_fillRow(devMenu, row, x0, x1);
		displayName(getMainProgramFilename(), info, sizeof(info));
		dev_write(devMenu, info, x0, row, x1);
	}
	row++;

	textLib->charAttr.palette = DEV_PAL_LABEL;
	dev_write(devMenu, "TOKENS", x0, row, x1);
	textLib->charAttr.palette = DEV_PAL_BODY;
	snprintf(info, sizeof(info), "%d/%d", core->interpreter->tokenizer.numTokens, MAX_TOKENS);
	dev_writeRight(devMenu, info, x0, row, x1);
	row++;

	textLib->charAttr.palette = DEV_PAL_LABEL;
	dev_write(devMenu, "ROM", x0, row, x1);
	textLib->charAttr.palette = DEV_PAL_BODY;
	snprintf(info, sizeof(info), "%d/%d", data_currentSize(&core->interpreter->romDataManager), DATA_SIZE);
	dev_writeRight(devMenu, info, x0, row, x1);
	row++;

	if(devMenu->lastError.code == ErrorNone)
	{
		textLib->charAttr.palette = DEV_PAL_OK;
		dev_write(devMenu, "READY TO RUN", x0, row, x1);
		row++;
	}
	row++;

	// ---- shortcuts ----
	textLib->charAttr.palette = DEV_PAL_LABEL;
	dev_write(devMenu, "SHORTCUTS", x0, row, x1);
	row++;

	textLib->charAttr.palette = DEV_PAL_BODY;
	perLine = (x1 - x0 + 1) / DEV_SHORTCUT_WIDTH;
	if(perLine < 1)
	{
		perLine = 1;
	}
	for(i = 0; i < (int)(sizeof(devShortcuts) / sizeof(devShortcuts[0])); i++)
	{
		int column = i % perLine;

		if(devShortcuts[i].label)
		{
			snprintf(info, sizeof(info), "[%s] %s", devShortcuts[i].key, devShortcuts[i].label);
		}
		else
		{
			snprintf(info, sizeof(info), "[%s] DEBUG %s", devShortcuts[i].key, core->interpreter->debug ? "ON" : "OFF");
		}
		dev_write(devMenu, info, x0 + column * DEV_SHORTCUT_WIDTH, row, x1);
		if(column == perLine - 1 || i == (int)(sizeof(devShortcuts) / sizeof(devShortcuts[0])) - 1)
		{
			row++;
		}
	}
	row++;

	// ---- editor programs ----
	// this heading is also where the editors drop zone starts, see dev_dropZoneAt
	devMenu->editorsRow = row;
	if(devMenu->dropZone == DevDropZoneEditors)
	{
		textLib->charAttr.palette = DEV_PAL_WARNING;
		dev_fillRow(devMenu, row, x0, x1);
		dev_write(devMenu, "DROP TO ADD IT", x0, row, x1);
	}
	else
	{
		textLib->charAttr.palette = DEV_PAL_LABEL;
		dev_fillRow(devMenu, row, x0, x1);
		dev_write(devMenu, "EDITOR PROGRAMS", x0, row, x1);
	}
	row++;

	for(i = 0; i < devMenu->settings->numTools; i++)
	{
		int removeX = x1 - 2;

		textLib->charAttr.palette = DEV_PAL_BUTTON;
		dev_fillRow(devMenu, row, x0, removeX - 1);
		dev_write(devMenu, devMenu->settings->toolNames[i], x0 + 1, row, removeX - 2);
		textLib->charAttr.palette = DEV_PAL_ERROR;
		dev_fillRow(devMenu, row, removeX, x1);
		dev_write(devMenu, "[X]", removeX, row, x1);
		dev_addItem(devMenu, DevItemTool, i, x0, removeX - 1, row, 1, DEV_PAL_BUTTON);
		dev_addItem(devMenu, DevItemToolRemove, i, removeX, x1, row, 1, DEV_PAL_ERROR);
		row++;
	}
	textLib->charAttr.palette = DEV_PAL_LABEL;
	if(devMenu->settings->numTools == 0)
	{
		dev_write(devMenu, "NONE", x0 + 1, row, x1);
		row++;
	}
	if(devMenu->settings->numTools < MAX_TOOLS)
	{
		row += dev_writeWrapped(devMenu, "DROP A PROGRAM ANYWHERE BELOW TO ADD IT", x0 + 1, row, x1, -1, -1);
	}
	row++;

	// ---- persistent ram ----
	{
		int palette = devMenu->clearRamArmed ? DEV_PAL_WARNING : DEV_PAL_BUTTON;
		int rows;

		textLib->charAttr.palette = palette;
		rows = dev_writeWrapped(devMenu,
			devMenu->clearRamArmed ? "CLICK AGAIN TO CONFIRM" : "CLEAR PERSISTENT RAM",
			x0 + 1,
			row,
			x1,
			x0,
			x1);
		dev_addItem(devMenu, DevItemClearRam, -1, x0, x1, row, rows, palette);
		row += rows;
	}

	textLib->charAttr.palette = DEV_PAL_LABEL;
	row += dev_writeWrapped(devMenu, "MAY DELETE GAME STATE OR HIGH SCORES OF THIS PROGRAM", x0 + 2, row, x1, -1, -1);
	row++;

	devMenu->contentHeight = row;
	textLib->charAttr.palette = DEV_PAL_BODY;
}

// ================ Scrolling ================

static void dev_setScroll(struct DevMenu *devMenu, int scrollY)
{
	struct Core *core = devMenu->runner->core;
	struct IORegisters *io = &core->machine->ioRegisters;
	int shownHeight = io->shown.height ? io->shown.height : SCREEN_HEIGHT;
	int max = (devMenu->contentHeight + (io->safe.bottom + 7) / 8) * 8 - shownHeight;

	if(max < 0)
	{
		max = 0;
	}
	if(scrollY > max)
	{
		scrollY = max;
	}
	if(scrollY < 0)
	{
		scrollY = 0;
	}
	devMenu->scrollY = scrollY;
	core->machine->videoRegisters.scrollAY = (uint16_t)scrollY;
	machine_suspendEnergySaving(core, 2);
}

void dev_scroll(struct DevMenu *devMenu, int deltaPixels)
{
	dev_setScroll(devMenu, devMenu->scrollY + deltaPixels);
}

void dev_relayout(struct DevMenu *devMenu)
{
	dev_draw(devMenu);
	dev_setScroll(devMenu, devMenu->scrollY);
}

// ================ Interaction ================

static int dev_hitTest(struct DevMenu *devMenu, float touchX, float touchY)
{
	int cx, cy, i;

	if(touchX < 0 || touchY < 0)
	{
		return -1;
	}
	cx = (int)touchX / 8;
	cy = ((int)touchY + devMenu->scrollY) / 8;
	for(i = 0; i < devMenu->numItems; i++)
	{
		struct DevItem *item = &devMenu->items[i];

		if(cx >= item->fromX && cx <= item->toX && cy >= item->row && cy < item->row + item->height)
		{
			return i;
		}
	}
	return -1;
}

static void dev_highlightItem(struct DevMenu *devMenu, int index, bool pressed)
{
	struct DevItem *item = &devMenu->items[index];

	txtlib_setCellsAttr(&devMenu->textLib,
		item->fromX,
		item->row,
		item->toX,
		item->row + item->height - 1,
		pressed ? DEV_PAL_TITLE : item->palette,
		-1,
		-1,
		-1);
}

// returns false when the menu is gone and devMenu must not be touched again
static bool dev_activate(struct DevMenu *devMenu, int index)
{
	struct DevItem *item = &devMenu->items[index];

	if(item->type != DevItemClearRam && devMenu->clearRamArmed)
	{
		devMenu->clearRamArmed = false;
	}

	switch(item->type)
	{
	case DevItemTool:
		runToolProgram(devMenu->settings->tools[item->index]);
		return false;

	case DevItemToolRemove:
		settings_removeTool(devMenu->settings, item->index);
		settings_save(devMenu->settings);
		dev_relayout(devMenu);
		return true;

	case DevItemClearRam:
		if(devMenu->clearRamArmed)
		{
			devMenu->clearRamArmed = false;
			dev_clearPersistentRam();
			dev_relayout(devMenu);
			overlay_message(devMenu->runner->core, "PERSISTENT RAM CLEARED");
		}
		else
		{
			devMenu->clearRamArmed = true;
			dev_relayout(devMenu);
		}
		return true;
	}
	return true;
}

void dev_show(struct DevMenu *devMenu, bool reload)
{
	struct Core *core = devMenu->runner->core;
	struct TextLib *textLib = &devMenu->textLib;

	if(reload)
	{
		devMenu->lastError = runner_loadProgram(devMenu->runner, getMainProgramFilename());
	}

	textLib->core = core;

	itp_endProgram(core);
	machine_reset(core, true);
	overlay_reset(core);

	// The menu owns the whole screen. A COMPAT program leaves interpreter->compat set,
	// which crops rendering to a centred 160x128 box (video_renderScreen) and offsets
	// every touch coordinate by the same amount (core_handleInput) -- so the page would
	// be clipped to 20x16 cells and mis-hit-tested. Clear it before handling input;
	// leaving the menu recompiles and reruns the program, which sets it again.
	core->interpreter->compat = false;
	delegate_controlsDidChange(core);

	core_handleInput(core, &coreInput);
	overlay_updateLayout(core, &coreInput);

	core->machineInternals->isEnergySaving = true;

	txtlib_clearScreen(textLib);
	textLib->bg = 0;
	textLib->windowBg = 0;
	textLib->fontCharOffset = DEV_FONT_OFFSET;

	memcpy(&core->machine->colorRegisters, dev_colors, sizeof(dev_colors));
	memcpy(&core->machine->videoRam.characters[DEV_FONT_OFFSET], dev_font, sizeof(dev_font));

	devMenu->scrollY = 0;
	devMenu->pressedItem = -1;
	devMenu->lastTouch = false;
	devMenu->dragging = false;
	devMenu->clearRamArmed = false;
	devMenu->dropZone = DevDropZoneNone;
	devMenu->dropTarget = DevDropZoneNone;

	dev_relayout(devMenu);

	setMouseEnabled(true);
}

void dev_update(struct DevMenu *devMenu, struct CoreInput *input)
{
	struct Core *core = devMenu->runner->core;
	struct IORegisters *io = &core->machine->ioRegisters;
	bool touch;
	float touchX, touchY;

	core_handleInput(core, input);
	overlay_updateLayout(core, input);

	// the window was resized or the safe area moved, reflow the page
	if(io->shown.width != devMenu->lastShownWidth || io->shown.height != devMenu->lastShownHeight ||
	   io->safe.left != devMenu->lastSafeLeft || io->safe.top != devMenu->lastSafeTop ||
	   io->safe.right != devMenu->lastSafeRight || io->safe.bottom != devMenu->lastSafeBottom)
	{
		devMenu->pressedItem = -1;
		dev_relayout(devMenu);
	}

	touch = io->status.touch;
	touchX = io->touchX;
	touchY = io->touchY;

	if(touch && !devMenu->lastTouch)
	{
		// just pressed
		devMenu->dragStartTouchY = touchY;
		devMenu->dragStartScrollY = devMenu->scrollY;
		devMenu->dragging = false;
		devMenu->pressedItem = dev_hitTest(devMenu, touchX, touchY);
		if(devMenu->pressedItem >= 0)
		{
			dev_highlightItem(devMenu, devMenu->pressedItem, true);
		}
	}
	else if(touch)
	{
		// held: past the threshold this is a scroll, not a press
		if(!devMenu->dragging && fabsf(touchY - devMenu->dragStartTouchY) > DEV_DRAG_THRESHOLD)
		{
			devMenu->dragging = true;
			if(devMenu->pressedItem >= 0)
			{
				dev_highlightItem(devMenu, devMenu->pressedItem, false);
				devMenu->pressedItem = -1;
			}
			if(devMenu->clearRamArmed)
			{
				devMenu->clearRamArmed = false;
				dev_relayout(devMenu);
			}
		}
		if(devMenu->dragging)
		{
			dev_setScroll(devMenu, devMenu->dragStartScrollY - (int)(touchY - devMenu->dragStartTouchY));
		}
	}
	else if(devMenu->lastTouch)
	{
		// just released
		int pressed = devMenu->pressedItem;

		devMenu->pressedItem = -1;
		devMenu->lastTouch = false;
		if(pressed >= 0)
		{
			dev_highlightItem(devMenu, pressed, false);
			if(!devMenu->dragging && dev_hitTest(devMenu, touchX, touchY) == pressed)
			{
				devMenu->dragging = false;
				if(!dev_activate(devMenu, pressed))
				{
					return;
				}
			}
		}
		devMenu->dragging = false;
	}
	devMenu->lastTouch = touch;

	overlay_draw(core, false);
}

// The page is split in two, not into a small target and a big fallback: the
// editors zone is everything from the EDITOR PROGRAMS heading to the bottom.
static enum DevDropZone dev_dropZoneAt(struct DevMenu *devMenu, float screenY)
{
	if(screenY < 0)
	{
		// no position from the platform, fall back to replacing the main program
		return DevDropZoneMainProgram;
	}
	if(((int)screenY + devMenu->scrollY) / 8 >= devMenu->editorsRow)
	{
		return DevDropZoneEditors;
	}
	return DevDropZoneMainProgram;
}

void dev_handleDropPosition(struct DevMenu *devMenu, float screenY)
{
	enum DevDropZone zone = dev_dropZoneAt(devMenu, screenY);

	devMenu->dropTarget = zone;
	if(zone != devMenu->dropZone)
	{
		devMenu->dropZone = zone;
		dev_relayout(devMenu);
	}
}

void dev_handleDropEnd(struct DevMenu *devMenu)
{
	if(devMenu->dropZone != DevDropZoneNone)
	{
		devMenu->dropZone = DevDropZoneNone;
		dev_relayout(devMenu);
	}
}

bool dev_handleDropFile(struct DevMenu *devMenu, const char *filename, float screenY)
{
	// Prefer the zone the page already highlighted from SDL_EVENT_DROP_POSITION: that
	// is what the user aimed at, and it is the only source that is reliable on every
	// backend. SDL_EVENT_DROP_FILE carries the last reported position too, but only as
	// a copy that some backends never fill in -- use it just as a fallback.
	enum DevDropZone zone = devMenu->dropTarget;

	if(zone == DevDropZoneNone)
	{
		// no hover position was ever reported, all we have is the file event's copy
		zone = dev_dropZoneAt(devMenu, screenY);
	}
	devMenu->dropZone = DevDropZoneNone;
	devMenu->dropTarget = DevDropZoneNone;
	if(zone != DevDropZoneEditors)
	{
		// let main.c load it as the main program instead
		dev_relayout(devMenu);
		return false;
	}

	if(settings_addTool(devMenu->settings, filename))
	{
		settings_save(devMenu->settings);
		dev_relayout(devMenu);
	}
	else
	{
		dev_relayout(devMenu);
		overlay_message(devMenu->runner->core, "TOO MANY PROGRAMS");
	}
	return true;
}

static void dev_clearPersistentRam(void)
{
	char ramFilename[FILENAME_MAX];

	getRamFilename(ramFilename);
	remove(ramFilename);
}

#endif
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


// Knobs for a device that needs more punch than Apple's numbers give. Keep them
// relative: clamping a minimum duration instead would collapse Rigid, Selection
// and Light into Medium.
#define HAPTIC_INTENSITY_SCALE 1.0f
#define HAPTIC_DURATION_SCALE 1.0f

#define HAPTIC_MAX_PULSES 4

struct HapticPulse
{
	uint16_t onset; // ms from the start of the pattern
	uint16_t duration; // ms, encodes sharpness: short is sharp, long is dull
	float intensity; // 0..1
};

struct HapticPattern
{
	int numPulses;
	struct HapticPulse pulses[HAPTIC_MAX_PULSES];
};

struct HapticQueuedPulse
{
	uint64_t at; // SDL ticks at which the pulse must be played
	uint16_t duration;
	float intensity;
};

// try to replicate Apple's nine iOS patterns
// Sauce: https://developer.apple.com/design/human-interface-guidelines/playing-haptics
static const struct HapticPattern hapticPatterns[] = {
	{0, {{0, 0, 0.0f}}}, // None
	{4, {{0, 12, 0.8f}, {50, 12, 0.8f}, {136, 12, 1.0f}, {236, 12, 0.6f}}}, // Error
	{2, {{0, 12, 0.9f}, {134, 12, 0.7f}}}, // Warning
	{2, {{0, 12, 0.7f}, {116, 12, 1.0f}}}, // Success
	{1, {{0, 20, 1.0f}}}, // Heavy
	{1, {{0, 10, 0.6f}}}, // Light
	{1, {{0, 15, 0.8f}}}, // Medium
	{1, {{0, 8, 0.9f}}}, // Rigid
	{1, {{0, 25, 0.7f}}}, // Soft
	{1, {{0, 8, 0.6f}}}, // Selection
};

static SDL_Haptic *hapticDevice = NULL;
static struct HapticQueuedPulse hapticQueue[HAPTIC_MAX_PULSES];
static int hapticQueueCount = 0;
static int hapticQueueIndex = 0;

void haptic_init(void)
{
	// SDL_GetHaptics returns a non NULL but empty list when there is no device,
	// which is the normal case on a desktop, so the count has to be checked or
	// SDL_OpenHaptic(0) fails and logs on every launch.
	int numHaptics = 0;
	SDL_HapticID *haptics = SDL_GetHaptics(&numHaptics);
	if(haptics)
	{
		if(numHaptics > 0)
		{
			hapticDevice = SDL_OpenHaptic(haptics[0]);
			if(!hapticDevice)
				SDL_Log("Haptic: %s", SDL_GetError());
		}
		SDL_free(haptics);
	}

	if(!hapticDevice)
		return;

	// SDL_PlayHapticRumble needs this, and on Android it claims the one and only
	// SDL_HAPTIC_LEFTRIGHT effect slot the built in vibrator offers.
	if(!SDL_InitHapticRumble(hapticDevice))
	{
		SDL_Log("Haptic: %s", SDL_GetError());
		SDL_CloseHaptic(hapticDevice);
		hapticDevice = NULL;
	}
}

void haptic_deinit(void)
{
	if(!hapticDevice)
		return;

	SDL_StopHapticRumble(hapticDevice);
	SDL_CloseHaptic(hapticDevice);
	hapticDevice = NULL;
	hapticQueueCount = 0;
	hapticQueueIndex = 0;
}

void haptic_play(enum HapticMode mode)
{
	if(!hapticDevice)
		return;

	if(mode <= None || mode > Selection)
		return;

	const struct HapticPattern *pattern = &hapticPatterns[mode];
	uint64_t now = SDL_GetTicks();

	for(int i = 0; i < pattern->numPulses; i++)
	{
		hapticQueue[i].at = now + pattern->pulses[i].onset;
		hapticQueue[i].duration = pattern->pulses[i].duration;
		hapticQueue[i].intensity = pattern->pulses[i].intensity;
	}
	hapticQueueCount = pattern->numPulses;
	hapticQueueIndex = 0;

	// Plays the first pulse right away, the frame loop plays the others.
	haptic_update();
}

void haptic_update(void)
{
	if(!hapticDevice || hapticQueueIndex >= hapticQueueCount)
		return;

	const struct HapticQueuedPulse *pulse = &hapticQueue[hapticQueueIndex];
	if(SDL_GetTicks() < pulse->at)
		return;

	SDL_PlayHapticRumble(
		hapticDevice, pulse->intensity * HAPTIC_INTENSITY_SCALE, (Uint32)(pulse->duration * HAPTIC_DURATION_SCALE));
	++hapticQueueIndex;
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


#if HARNESS_TESTS
#endif

#if defined(_WIN32)
#include <SDL3/SDL_main.h>
#endif

#if SCREENSHOTS
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <math.h>
#include <string.h>

const char *defaultDisk = "Disk.rmx";
// XXX: Change the default scale on linux
// const int defaultWindowScale = 4;
const int defaultWindowScale = 1;
const int joyAxisThreshold = 16384;

const int keyboardControls[2][2][8] = {
// mapping 0
	{// up, down, left, right, button A, button B, alt. button A, alt. button B
		{SDL_SCANCODE_UP,
		 SDL_SCANCODE_DOWN,
		 SDL_SCANCODE_LEFT,
		 SDL_SCANCODE_RIGHT,
		 SDL_SCANCODE_Z,
		 SDL_SCANCODE_X,
		 SDL_SCANCODE_N,
		 SDL_SCANCODE_M},
		{SDL_SCANCODE_E,
		 SDL_SCANCODE_D,
		 SDL_SCANCODE_S,
		 SDL_SCANCODE_F,
		 SDL_SCANCODE_TAB,
		 SDL_SCANCODE_Q,
		 SDL_SCANCODE_LSHIFT,
		 SDL_SCANCODE_A}
	},
// mapping 1
	{// up, down, left, right, button A, button B, alt. button A, alt. button B
		{SDL_SCANCODE_UP,
		 SDL_SCANCODE_DOWN,
		 SDL_SCANCODE_LEFT,
		 SDL_SCANCODE_RIGHT,
		 SDL_SCANCODE_J,
		 SDL_SCANCODE_K,
		 SDL_SCANCODE_I,
		 SDL_SCANCODE_U},
		{SDL_SCANCODE_UP,
		 SDL_SCANCODE_DOWN,
		 SDL_SCANCODE_LEFT,
		 SDL_SCANCODE_RIGHT,
		 SDL_SCANCODE_H,
		 SDL_SCANCODE_L,
		 SDL_SCANCODE_O,
		 SDL_SCANCODE_Y}
	}
};

void update(void *arg);
void updateScreenRect(int winW, int winH);
void updateSafeArea();
void screenPosition(float windowX, float windowY, float *screenX, float *screenY);
void setTouchPosition(int windowX, int windowY);
void toggleZoom(void);
void changeVolume(int delta);
void audioCallback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount);
void saveScreenshot(void *pixels, int pitch, int scale);
void saveThumbnail(void *pixels, int pitch);
void requestThumbnail(void);

bool eventFilter(void *userdata, SDL_Event *event)
{
	if(event->type == SDL_EVENT_WILL_ENTER_BACKGROUND)
		core_willSuspendProgram(userdata);

	return false;
}

#ifdef __EMSCRIPTEN__
void onloaded(const char *filename);
void onerror(const char *filename);
#endif

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
SDL_Texture *texture = NULL;
SDL_AudioStream *audioStream = NULL;
#if SDL_SCALING
float rendererScale = 1;
#endif

struct Runner runner;
#if DEV_MENU
struct DevMenu devMenu;
#endif
struct Settings settings;
struct CoreInput coreInput;

enum MainState mainState = MainStateUndefined;
char mainProgramFilename[FILENAME_MAX] = "";

#if HARNESS_TESTS
// -test drives the shared harness through the real SDL event, audio and render path
struct HarnessSuite testSuite;
int testCaseIndex = 0;
bool testCaseStarted = false;
bool testCaseRunning = false;
#endif

int numJoysticks = 0;
SDL_Joystick *joysticks[2] = {NULL, NULL};
SDL_FRect screenRect;
bool quit = false;
bool releasedTouch = false;
bool audioStarted = false;
bool mouseEnabled = false;
int messageNumber = 0;
bool hasUsedInputLastUpdate = false;
int screenshotRequestedWithScale = 0;
bool thumbnailRequested = false;
int thumbnailRunFrames = 0;
int volume = 0; // 0 = max, it's a bit shift

// SDL's SDL_main shim requires non-const char *argv[]
#if defined(__ANDROID__) || defined(_WIN32)
int main(int argc, char *argv[])
#else
int main(int argc, const char *argv[])
#endif
{
	memset(&coreInput, 0, sizeof(struct CoreInput));

	coreInput.width = 216; //-32;
	coreInput.height = 384; //-16;
	// TEMP:
	// coreInput.safe.left=1;
	// coreInput.safe.top=1;
	// coreInput.safe.right=1;
	// coreInput.safe.bottom=1;

	settings_init(&settings, mainProgramFilename, argc, argv);
	runner_init(&runner);
#if DEV_MENU
	dev_init(&devMenu, &runner, &settings);
#endif

	if(runner_isOkay(&runner))
	{
		SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_HAPTIC);

		// SDL_EventState(SDL_DROPFILE, SDL_ENABLE);
		SDL_Event event;
		while(SDL_PollEvent(&event))
		{
			switch(event.type)
			{
			case SDL_EVENT_DROP_FILE: {
				strncpy(mainProgramFilename, event.drop.data, FILENAME_MAX - 1);
				// TODO: Do I need to free?
				// SDL_free(event.drop.data);
				break;
			}
			}
		}

		Uint32 windowFlags = SDL_WINDOW_RESIZABLE;

		// const char *windowTitle = "LowResRMX";
		const char *windowTitle=NULL;

		window = SDL_CreateWindow(
			windowTitle, SCREEN_WIDTH * defaultWindowScale, SCREEN_HEIGHT * defaultWindowScale, windowFlags);
		renderer = SDL_CreateRenderer(window, NULL);
		texture =
			SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
		SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);

#if defined(__ANDROID__)
		SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN);
#else
		if(settings.session.fullscreen)
		{
			SDL_SetWindowFullscreen(window, false);
		}
#endif

		SDL_AudioSpec desiredAudioSpec = {
			.freq = 44100,
			.format = SDL_AUDIO_S16LE,
			.channels = NUM_CHANNELS,
		};
		audioStream =
			SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &desiredAudioSpec, &audioCallback, runner.core);

		// Used and android for haptic feedback and keyboard closed
		haptic_init();

		SDL_AddEventWatch(&eventFilter, runner.core);

		// Will serve as fill coreInput that will be used later to init SHOWN, SAFE and WINDOW
		int width, height;
		SDL_GetWindowSize(window, &width, &height);
		updateScreenRect(width, height);
		updateSafeArea();

#if HARNESS_TESTS
		if(settings.session.test)
		{
			harness_suiteInit(&testSuite, "test.harness/build");
			if(!harness_suiteAddPath(&testSuite, settings.session.testPath, NULL) ||
			   harness_suiteCount(&testSuite) == 0)
			{
				printf("no cases found at %s\n", settings.session.testPath);
				quit = true;
			}
			mainState = MainStateTest;
		}
		else
#endif
		{
			bootNX(&coreInput);
			if(hasProgram())
			{
				machine_poke(runner.core, bootIntroStateAddress, BootIntroStateProgramAvailable);
			}
		}

#ifdef __EMSCRIPTEN__
		emscripten_set_main_loop_arg(update, NULL, -1, true);
#else

		while(!quit)
		{
			Uint32 ticks = SDL_GetTicks();

			update(NULL);

			if(!settings.session.disabledelay || runner.core->machineInternals->isEnergySaving)
			{
				// limit to 60 FPS
				Uint32 ticksDelta = SDL_GetTicks() - ticks;
				if(ticksDelta < 16)
				{
					SDL_Delay(16 - ticksDelta);
				}
			}
		}

		core_willSuspendProgram(runner.core);
#endif
	}

	// closeJoysticks();

	haptic_deinit();

	SDL_DestroyAudioStream(audioStream);

	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);

	SDL_Quit();

	runner_deinit(&runner);

#if HARNESS_TESTS
	if(settings.session.test)
	{
		int exitCode = harness_exitCode(&testSuite);
		harness_suiteDeinit(&testSuite);
		return exitCode;
	}
#endif

	return 0;
}

void bootNX(struct CoreInput *input)
{
	mainState = MainStateBootIntro;

	struct CoreError error = core_compileProgram(runner.core, bootIntroSourceCode, true);
	if(error.code != ErrorNone)
	{
		core_traceError(runner.core, error);
	}

	// Will use coreInput that was feed with screen and safe to setup SHOWN and SAFE
	core_handleInput(runner.core, input);

	runner.core->interpreter->debug = false;
	core_willRunProgram(runner.core, SDL_GetTicks() / 1000);
}

void rebootNX(struct CoreInput *input)
{
	core_willSuspendProgram(runner.core);

	mainProgramFilename[0] = 0;
	bootNX(&coreInput);
}

bool hasProgram()
{
	return mainProgramFilename[0] != 0;
}

const char *getMainProgramFilename()
{
	return mainProgramFilename;
}

void selectProgram(const char *filename)
{
	strncpy(mainProgramFilename, filename, FILENAME_MAX - 1);
	if(mainState == MainStateBootIntro)
	{
		machine_poke(runner.core, bootIntroStateAddress, BootIntroStateProgramAvailable);
	}
	else
	{
		runMainProgram();
	}
}

void runMainProgram()
{
	core_willSuspendProgram(runner.core);

	struct CoreError error = runner_loadProgram(&runner, mainProgramFilename);
#if DEV_MENU
	devMenu.lastError = error;
#endif
	if(error.code != ErrorNone)
	{
#if DEV_MENU
		core_setDebug(runner.core, true);
		showDevMenu();
#else
		core_traceError(runner.core, error);
#endif
	}
	else
	{
		core_handleInput(runner.core, &coreInput);
		core_willRunProgram(runner.core, SDL_GetTicks() / 1000);
		mainState = MainStateRunningProgram;
	}
}

void runToolProgram(const char *filename)
{
	core_willSuspendProgram(runner.core);

	struct CoreError error = runner_loadProgram(&runner, filename);
	if(error.code == ErrorNone)
	{
		mainState = MainStateRunningTool;
		runner.core->interpreter->debug = false;
		core_handleInput(runner.core, &coreInput);
		core_willRunProgram(runner.core, SDL_GetTicks() / 1000);
	}
	else
	{
		core_traceError(runner.core, error);
	}
}

void showDevMenu()
{
#if DEV_MENU
	core_willSuspendProgram(runner.core);

	bool reload = (mainState == MainStateRunningTool);
	mainState = MainStateDevMenu;
	core_endThumbnail(runner.core);
	dev_show(&devMenu, reload);
#endif
}

bool usesMainProgramAsDisk()
{
	return (mainState == MainStateRunningTool);
}

void getDiskFilename(char *outputString)
{
	if(usesMainProgramAsDisk())
	{
		strncpy(outputString, mainProgramFilename, FILENAME_MAX - 1);
	}
	else
	{
		strncpy(outputString, mainProgramFilename, FILENAME_MAX - 1);
		char *separator = strrchr(outputString, PATH_SEPARATOR_CHAR);
		if(separator)
		{
			separator++;
			*separator = 0;
			strncat(outputString, defaultDisk, FILENAME_MAX - 1);
		}
		else
		{
			strncpy(outputString, defaultDisk, FILENAME_MAX - 1);
		}
	}
}

void getRamFilename(char *outputString)
{
#if defined(__ANDROID__)
	const char *prefPath = SDL_GetAndroidInternalStoragePath();
#else
	char *prefPath = SDL_GetPrefPath("martin_mauchauffee", "LowResRMX");
#endif
	if(prefPath)
	{
		strncpy(outputString, prefPath, FILENAME_MAX - 1);

		char *separator = strrchr(mainProgramFilename, PATH_SEPARATOR_CHAR);
		if(separator)
		{
			separator++;
			strncat(outputString, separator, FILENAME_MAX - 1);
		}
		else
		{
			strncat(outputString, mainProgramFilename, FILENAME_MAX - 1);
		}

		char *postfix = strrchr(outputString, '.');
		if(postfix)
		{
			*postfix = 0;
		}
		strncat(outputString, ".dat", FILENAME_MAX - 1);

#if !defined(__ANDROID__)
		SDL_free(prefPath);
#endif
	}
	else
	{
		outputString[0] = 0;
	}
}

void getThumbnailFilename(char *outputString)
{
	strncpy(outputString, mainProgramFilename, FILENAME_MAX - 1);

	char *separator = strrchr(outputString, PATH_SEPARATOR_CHAR);
	char *postfix = strrchr(separator ? separator : outputString, '.');
	if(postfix)
	{
		*postfix = 0;
	}
	strncat(outputString, ".png", FILENAME_MAX - 1);
}

void updateMouseMode()
{
	SDL_ShowCursor();
}

void setMouseEnabled(bool enabled)
{
	mouseEnabled = enabled;
	updateMouseMode();
}

void update(void *arg)
{
	SDL_Event event;
	bool hasInput = false;
	bool forceRender = false;

	haptic_update();

	if(releasedTouch)
	{
		coreInput.touch = false;
		releasedTouch = false;
	}

	if(thumbnailRunFrames > 0 && --thumbnailRunFrames == 0)
	{
		requestThumbnail();
		forceRender = true;
	}

	while(SDL_PollEvent(&event))
	{
		switch(event.type)
		{
		case SDL_EVENT_QUIT:
			quit = true;
			break;

		case SDL_EVENT_WINDOW_RESIZED:
			updateScreenRect(event.window.data1, event.window.data2);
			overlay_clear(runner.core);
			overlay_updateState(runner.core);
			forceRender = true;
			break;

		case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED:
			updateSafeArea();
			overlay_clear(runner.core);
			overlay_updateState(runner.core);
			forceRender = true;
			break;

		case SDL_EVENT_SCREEN_KEYBOARD_SHOWN:
			runner.core->machine->ioRegisters.status.keyboardVisible = true;
			// SDL_Log("Keyboard was set on");
			break;

		case SDL_EVENT_SCREEN_KEYBOARD_HIDDEN:
			runner.core->machine->ioRegisters.status.keyboardVisible = false;
			// SDL_Log("Keyboard was set off");
			break;

		case SDL_EVENT_DROP_FILE: {
			if(hasPostfix(event.drop.data, ".rmx") || hasPostfix(event.drop.data, ".RMX"))
			{
#if DEV_MENU
				float dropX, dropY;
				screenPosition(event.drop.x, event.drop.y, &dropX, &dropY);
				bool handled =
					(mainState == MainStateDevMenu && dev_handleDropFile(&devMenu, event.drop.data, dropY));
				if(!handled)
				{
					selectProgram(event.drop.data);
				}
#else
				selectProgram(event.drop.data);
#endif
				forceRender = true;
			}
			else
			{
				overlay_message(runner.core, "NOT NX FORMAT");
			}
			// SDL_free(event.drop.data);
			break;
		}

		case SDL_EVENT_KEY_DOWN: {
			SDL_Keycode keycode = event.key.key;
			SDL_Scancode scancode = event.key.scancode;

			if(event.key.mod == 0)
			{
				hasInput = true;
			}

			// text input
			if(keycode == SDLK_RETURN)
			{
				coreInput.key = CoreInputKeyReturn;
			}
			else if(keycode == SDLK_BACKSPACE)
			{
				coreInput.key = CoreInputKeyBackspace;
			}
			else if(scancode == SDL_SCANCODE_UP)
			{
				coreInput.key = CoreInputKeyUp;
			}
			else if(scancode == SDL_SCANCODE_DOWN)
			{
				coreInput.key = CoreInputKeyDown;
			}
			else if(scancode == SDL_SCANCODE_LEFT)
			{
				coreInput.key = CoreInputKeyLeft;
			}
			else if(scancode == SDL_SCANCODE_RIGHT)
			{
				coreInput.key = CoreInputKeyRight;
			}
			else if(scancode == SDL_SCANCODE_DELETE)
			{
				coreInput.key = CoreInputKeyDelete;
			}
			else if(keycode >= SDLK_0 && keycode <= SDLK_9)
			{
				coreInput.key = keycode;
			}

#if HOT_KEYS
			// system
			if(event.key.mod & SDL_KMOD_CTRL)
			{
				if(keycode == SDLK_D)
				{
					core_setDebug(runner.core, !core_getDebug(runner.core));
					if(core_getDebug(runner.core))
					{
						overlay_message(runner.core, "DEBUG ON");
					}
					else
					{
						overlay_message(runner.core, "DEBUG OFF");
					}
				}
				// else if (keycode == SDLK_f)
				// {
				// 	if (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP)
				// 	{
				// 		SDL_SetWindowFullscreen(window, 0);
				// 	}
				// 	else
				// 	{
				// 		SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP);
				// 	}
				// 	updateMouseMode();
				// 	forceRender = true;
				// }
				else if(keycode == SDLK_R)
				{
					if(hasProgram())
					{
						runMainProgram();
						overlay_message(runner.core, "RELOADED");
					}
				}
				else if(keycode == SDLK_E)
				{
					rebootNX(&coreInput);
				}
				else if(keycode == SDLK_S)
				{
					screenshotRequestedWithScale = (event.key.mod & SDL_KMOD_SHIFT) ? 1 : 4;
					forceRender = true;
				}
				else if(keycode == SDLK_T)
				{
					requestThumbnail();
					forceRender = true;
				}
				else if(keycode == SDLK_Z)
				{
					toggleZoom();
					forceRender = true;
				}
				else if(keycode == SDLK_PLUS)
				{
					changeVolume(-1);
				}
				else if(keycode == SDLK_MINUS)
				{
					changeVolume(+1);
				}
			}
			else if(keycode == SDLK_ESCAPE)
			{
				// XXX: Always quit when press ESCAPE
				// quit = true;
				if(settings.session.disabledev)
				{
					quit = true;
				}
#if DEV_MENU
				else if(mainState == MainStateDevMenu)
				{
					// [ESC] is the only way out of the dev menu
					runMainProgram();
				}
				else if(hasProgram())
				{
					showDevMenu();
				}
#endif
			}
#if DEV_MENU
			// Bare-key dev menu shortcuts: no program is consuming input while the
			// menu is up. Keep in sync with devShortcuts[] in dev_menu.c.
			else if(mainState == MainStateDevMenu)
			{
				if(keycode == SDLK_R)
				{
					if(hasProgram())
					{
						runMainProgram();
						overlay_message(runner.core, "RELOADED");
					}
				}
				else if(keycode == SDLK_D)
				{
					core_setDebug(runner.core, !core_getDebug(runner.core));
					dev_relayout(&devMenu);
					forceRender = true;
				}
				else if(keycode == SDLK_E)
				{
					rebootNX(&coreInput);
				}
				else if(keycode == SDLK_S)
				{
					screenshotRequestedWithScale = (event.key.mod & SDL_KMOD_SHIFT) ? 1 : 4;
					forceRender = true;
				}
				else if(keycode == SDLK_T)
				{
					if(hasProgram())
					{
						runMainProgram();
						thumbnailRunFrames = 1;
					}
					else
					{
						overlay_message(runner.core, "NO PROGRAM");
					}
					forceRender = true;
				}
				else if(keycode == SDLK_Z)
				{
					toggleZoom();
					forceRender = true;
				}
				else if(keycode == SDLK_PLUS || keycode == SDLK_EQUALS || scancode == SDL_SCANCODE_KP_PLUS)
				{
					changeVolume(-1);
				}
				else if(keycode == SDLK_MINUS || scancode == SDL_SCANCODE_KP_MINUS)
				{
					changeVolume(+1);
				}
			}
#endif
			else if(settings.session.mapping == 1 && !core_isKeyboardEnabled(runner.core))
			{
				if(keycode == SDLK_SPACE)
				{
					toggleZoom();
					forceRender = true;
					hasInput = false;
				}
				else if(scancode == SDL_SCANCODE_KP_PLUS)
				{
					changeVolume(-1);
				}
				else if(scancode == SDL_SCANCODE_KP_MINUS)
				{
					changeVolume(+1);
				}
			}
#endif
			break;
		}

		case SDL_EVENT_TEXT_INPUT: {
			char key = event.text.text[0];
			hasInput = true;
			if(key >= ' ' && key <= '_')
			{
				coreInput.key = key;
			}
			else if(key >= 'a' && key <= 'z')
			{
				coreInput.key = key - 32;
			}
			break;
		}

		case SDL_EVENT_MOUSE_BUTTON_DOWN: {
			hasInput = true;
			setTouchPosition(event.button.x, event.button.y);
			coreInput.touch = true;
			break;
		}

		case SDL_EVENT_MOUSE_BUTTON_UP: {
			releasedTouch = true;
			break;
		}

		case SDL_EVENT_MOUSE_MOTION: {
			setTouchPosition(event.motion.x, event.motion.y);
			break;
		}

		case SDL_EVENT_DROP_POSITION: {
#if DEV_MENU
			if(mainState == MainStateDevMenu)
			{
				// show which half of the page the file would land in
				float dropX, dropY;
				screenPosition(event.drop.x, event.drop.y, &dropX, &dropY);
				dev_handleDropPosition(&devMenu, dropY);
				forceRender = true;
			}
#endif
			break;
		}

		case SDL_EVENT_DROP_COMPLETE: {
#if DEV_MENU
			if(mainState == MainStateDevMenu)
			{
				dev_handleDropEnd(&devMenu);
				forceRender = true;
			}
#endif
			break;
		}

		case SDL_EVENT_MOUSE_WHEEL: {
#if DEV_MENU
			if(mainState == MainStateDevMenu)
			{
				// three cells per notch, negated so the content follows the wheel
				dev_scroll(&devMenu, (int)(-event.wheel.y * 24.0f));
				forceRender = true;
			}
#endif
			break;
		}

			// case SDL_JOYDEVICEADDED:
			// case SDL_JOYDEVICEREMOVED:
			// {
			// 	configureJoysticks();
			// 	break;
			// }

			// case SDL_JOYBUTTONDOWN:
			// {
			// 	hasInput = true;
			// 	if (event.jbutton.button == 2)
			// 	{
			// 		coreInput.pause = true;
			// 	}
			// 	break;
			// }
		}
	}

	// const bool *state = SDL_GetKeyboardState(NULL);

	switch(mainState)
	{
	case MainStateUndefined:
		break;

	case MainStateBootIntro:
		if(hasInput && !hasProgram())
		{
			// user hint
			overlay_message(runner.core, "DRAG .RMX INTO WINDOW");
		}
		core_update(runner.core, &coreInput);
		if(machine_peek(runner.core, bootIntroStateAddress) == BootIntroStateReadyToRun)
		{
			machine_poke(runner.core, bootIntroStateAddress, BootIntroStateDone);
#ifdef __EMSCRIPTEN__
			emscripten_async_wget(mainProgramFilename, mainProgramFilename, onloaded, onerror);
#else
			runMainProgram();
#endif
		}
		break;

	case MainStateRunningProgram:
	case MainStateRunningTool:
		core_update(runner.core, &coreInput);
		if(hasInput)
		{
			if(runner.core->interpreter->state == StateEnd)
			{
				overlay_message(runner.core, "END OF PROGRAM");
			}
			else if(!coreInput.out_hasUsedInput && !hasUsedInputLastUpdate)
			{
				// user hints for controls
				// union IOAttributes attr = runner.core->machine->ioRegisters.attr;
				if(runner.core->machine->ioRegisters.status.keyboardVisible)
				// if (attr.keyboardEnabled)
				{
					overlay_message(runner.core, "KEYBOARD");
				}
			}
		}
		break;

	case MainStateTest:
#if HARNESS_TESTS
		if(testCaseIndex < harness_suiteCount(&testSuite))
		{
			if(!testCaseStarted)
			{
				testCaseStarted = true;
				testCaseRunning = harness_beginCase(&testSuite, runner.core, testCaseIndex);
				// the window title, never overlay_message: the overlay composites into the
				// frame and would change every '@check pixels hash
				SDL_SetWindowTitle(window, harness_statusLine(&testSuite));
			}

			if(testCaseRunning && !harness_caseDone(&testSuite))
			{
				harness_beforeUpdate(&testSuite, &coreInput);
				core_update(runner.core, &coreInput);
				harness_afterUpdate(&testSuite, runner.core, &coreInput);
			}

			if(!testCaseRunning || harness_caseDone(&testSuite))
			{
				harness_endCase(&testSuite, runner.core);
				++testCaseIndex;
				testCaseStarted = false;
			}
		}
		if(testCaseIndex >= harness_suiteCount(&testSuite))
		{
			harness_report(&testSuite, stdout);
			quit = true;
		}
#endif
		break;

	case MainStateDevMenu:
#if DEV_MENU
		dev_update(&devMenu, &coreInput);
#endif
		break;
	}

	hasUsedInputLastUpdate = coreInput.out_hasUsedInput;

	// In -test mode the harness is the only consumer of audio_renderAudio: a real audio device
	// pulling the same stateful renderer on its own thread would change every '@check audio hash.
#if HARNESS_TESTS
	if(!audioStarted && audioStream && !settings.session.test)
#else
	if(!audioStarted && audioStream)
#endif
	{
		audioStarted = true;
		SDL_ResumeAudioStreamDevice(audioStream);
	}

	if(core_shouldRender(runner.core) || forceRender)
	{
		SDL_RenderClear(renderer);

		void *pixels = NULL;
		int pitch = 0;
		SDL_LockTexture(texture, NULL, &pixels, &pitch);

		video_renderScreen(runner.core, pixels, pitch);

		if(screenshotRequestedWithScale > 0)
		{
			saveScreenshot(pixels, pitch, screenshotRequestedWithScale);
			screenshotRequestedWithScale = 0;
		}

		if(thumbnailRequested)
		{
			saveThumbnail(pixels, pitch);
			thumbnailRequested = false;
		}

		SDL_UnlockTexture(texture);
		SDL_RenderTexture(renderer, texture, NULL, &screenRect);

		SDL_RenderPresent(renderer);
	}
}

void updateSafeArea()
{
	SDL_Rect area;
	int w, h;
	SDL_GetWindowSize(window, &w, &h);
	SDL_GetWindowSafeArea(window, &area);
	// SDL_Log("Output %dx%d",w,h);
	// SDL_Log("Safe %dx%d %dx%d",area.x,area.y,area.w,area.h);

	coreInput.left = (int)((float)area.x / rendererScale);
	coreInput.top = (int)((float)area.y / rendererScale);
	coreInput.right = (int)((float)(w - area.w - area.x) / rendererScale);
	coreInput.bottom = (int)((float)(h - area.h - area.y) / rendererScale);

	// SDL_Log("SAFE: %dx%dx%dx%d",coreInput.left,coreInput.top,coreInput.right,coreInput.bottom);
}

void updateScreenRect(int winW, int winH)
{
	// SDL_Log("updateScreenRect %dx%d",winW,winH);

	float r = (float)winW / (float)winH;

	float width, height;

	if(r >= 9.0 / 16.0)
	{
		width = (float)winW;
		rendererScale = width / 216.0;
		height = 384.0 * rendererScale;
	}
	else
	{
		height = (float)winH;
		rendererScale = height / 384.0;
		width = 216.0 * rendererScale;
	}

	// SDL_Log("s:%.03f w:%.03f h:%.03f",rendererScale,width,height);

	screenRect.w = width;
	screenRect.h = height;
	screenRect.x = 0;
	screenRect.y = 0;

	coreInput.width = (int)((float)winW / rendererScale);
	coreInput.height = (int)((float)winH / rendererScale);

	// SDL_Log("SHOWN: %dx%d",coreInput.width,coreInput.height);

	// 	switch (settings.session.zoom)
	// 	{
	// 	case ZoomPixelPerfect:
	// 	{
	// 		int factor = fmax(1, fmin(winW / SCREEN_WIDTH, winH / SCREEN_HEIGHT));

	// 		int nxScreenW = SCREEN_WIDTH * factor;
	// 		int nxScreenH = SCREEN_HEIGHT * factor;

	// 		screenRect.w = nxScreenW;
	// 		screenRect.h = nxScreenH;
	// 		screenRect.x = (winW - nxScreenW) / 2;
	// 		screenRect.y = (winH - nxScreenH) / 2;
	// 		break;
	// 	}
	// 	case ZoomLarge:
	// 	{
	// 		float factor = fmax(1, fmin(winW / (float)SCREEN_WIDTH, winH / (float)SCREEN_HEIGHT));

	// 		int nxScreenW = SCREEN_WIDTH * factor;
	// 		int nxScreenH = SCREEN_HEIGHT * factor;

	// 		screenRect.w = nxScreenW;
	// 		screenRect.h = nxScreenH;
	// 		screenRect.x = (winW - nxScreenW) / 2;
	// 		screenRect.y = (winH - nxScreenH) / 2;
	// 		break;
	// 	}
	// 	case ZoomOverscan:
	// 	{
	// 		float factor = fmax(winW / (float)SCREEN_WIDTH, winH / (float)SCREEN_HEIGHT);

	// 		int nxScreenW = SCREEN_WIDTH * factor;
	// 		int nxScreenH = SCREEN_HEIGHT * factor;

	// 		screenRect.w = nxScreenW;
	// 		screenRect.h = nxScreenH;
	// 		screenRect.x = (winW - nxScreenW) / 2;
	// 		screenRect.y = (winH - nxScreenH) / 2;
	// 		break;
	// 	}
	// 	case ZoomSqueeze:
	// 		screenRect.w = winW;
	// 		screenRect.h = winH;
	// 		screenRect.x = 0;
	// 		screenRect.y = 0;
	// 		break;
	// 	}
	// #endif
	// SDL_SetTextInputRect(&screenRect);
}

// void configureJoysticks()
// {
// 	closeJoysticks();
// 	numJoysticks = SDL_NumJoysticks();
// 	if (numJoysticks > 2)
// 	{
// 		numJoysticks = 2;
// 	}
// 	for (int i = 0; i < numJoysticks; i++)
// 	{
// 		joysticks[i] = SDL_JoystickOpen(i);
// 	}
// }

// void closeJoysticks()
// {
// 	for (int i = 0; i < numJoysticks; i++)
// 	{
// 		SDL_JoystickClose(joysticks[i]);
// 		joysticks[i] = NULL;
// 	}
// 	numJoysticks = 0;
// }

void screenPosition(float windowX, float windowY, float *screenX, float *screenY)
{
	*screenX = (windowX - screenRect.x) * SCREEN_WIDTH / screenRect.w;
	*screenY = (windowY - screenRect.y) * SCREEN_HEIGHT / screenRect.h;
}

void setTouchPosition(int windowX, int windowY)
{
	screenPosition((float)windowX, (float)windowY, &coreInput.touchX, &coreInput.touchY);
}

void toggleZoom()
{
#ifdef __EMSCRIPTEN__
	settings.session.zoom = 1;
#else
	settings.session.zoom = (settings.session.zoom + 1) % 4;
#endif
	int width, height;
	SDL_GetWindowSize(window, &width, &height);
	updateScreenRect(width, height);
}

void changeVolume(int delta)
{
	volume += delta;
	if(volume < 0)
		volume = 0;
	if(volume > 6)
		volume = 6;
	char message[16];
	sprintf(message, "VOLUME %d%%", 100 >> volume);
	overlay_message(runner.core, message);
}

#define AUDIO_CALLBACK_BUFFER_SIZE 16384
static int16_t audio_callback_buffer[AUDIO_CALLBACK_BUFFER_SIZE / sizeof(int16_t)];

void audioCallback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount)
{
	while(additional_amount > 0)
	{
		int bytes_to_process = (additional_amount > (int)sizeof(audio_callback_buffer))
		? (int)sizeof(audio_callback_buffer)
		: additional_amount;
		int num_samples = bytes_to_process / sizeof(int16_t);

		audio_renderAudio(userdata, audio_callback_buffer, num_samples, 44100, volume);
		SDL_PutAudioStreamData(stream, audio_callback_buffer, bytes_to_process);

		additional_amount -= bytes_to_process;
	}
}

void saveScreenshot(void *pixels, int pitch, int scale)
{
#if SCREENSHOTS
	bool succeeded = screenshot_save(pixels, pitch, scale);
	if(succeeded)
	{
		overlay_message(runner.core, "SCREENSHOT SAVED");
	}
	else
	{
		overlay_message(runner.core, "SCREENSHOT ERROR");
	}
#endif
}

void saveThumbnail(void *pixels, int pitch)
{
#if SCREENSHOTS
	char filename[FILENAME_MAX];
	getThumbnailFilename(filename);

	if(runner.lastRunDidFail)
	{
		overlay_message(runner.core, "THUMBNAIL ERROR");
	}
	else if(screenshot_saveThumbnail(filename, pixels, pitch))
	{
		overlay_message(runner.core, "THUMBNAIL SAVED");
	}
	else
	{
		overlay_message(runner.core, "THUMBNAIL ERROR");
	}

	core_endThumbnail(runner.core);
#endif
}

void requestThumbnail(void)
{
	if(mainState != MainStateRunningProgram || !hasProgram())
	{
		overlay_message(runner.core, "NO PROGRAM");
		return;
	}

	runner.lastRunDidFail = false;

	if(!core_startThumbnail(runner.core))
	{
		overlay_message(runner.core, "END OF PROGRAM");
		return;
	}

	thumbnailRequested = true;
}

#ifdef __EMSCRIPTEN__

EM_JS(void, ready, (), { document.querySelector('body').classList.add("app-ready"); });

void onloaded(const char *filename)
{
	ready();
	// int width, height;
	// SDL_GetWindowSize(window, &width, &height);
	// updateScreenRect(width, height);
	runMainProgram();
}

void onerror(const char *filename)
{
}

#endif
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdlib.h>
#include <string.h>

void interpreterDidFail(void *context, struct CoreError coreError);
bool diskDriveWillAccess(void *context, struct DataManager *diskDataManager);
void diskDriveDidSave(void *context, struct DataManager *diskDataManager);
void diskDriveIsFull(void *context, struct DataManager *diskDataManager);
void controlsDidChange(void *context, struct ControlsInfo controlsInfo);
void persistentRamWillAccess(void *context, uint8_t *destination, int size);
void persistentRamDidChange(void *context, uint8_t *data, int size);

extern SDL_Window *window;

void runner_init(struct Runner *runner)
{
	memset(runner, 0, sizeof(struct Runner));

	struct Core *core = calloc(1, sizeof(struct Core));
	if(core)
	{
		core_init(core);

		runner->coreDelegate.context = runner;
		runner->coreDelegate.interpreterDidFail = interpreterDidFail;
		runner->coreDelegate.diskDriveWillAccess = diskDriveWillAccess;
		runner->coreDelegate.diskDriveDidSave = diskDriveDidSave;
		runner->coreDelegate.diskDriveIsFull = diskDriveIsFull;
		runner->coreDelegate.controlsDidChange = controlsDidChange;
		runner->coreDelegate.persistentRamWillAccess = persistentRamWillAccess;
		runner->coreDelegate.persistentRamDidChange = persistentRamDidChange;

		core_setDelegate(core, &runner->coreDelegate);

		runner->core = core;
	}
}

void runner_deinit(struct Runner *runner)
{
	if(runner->core)
	{
		core_deinit(runner->core);

		free(runner->core);
		runner->core = NULL;
	}
}

bool runner_isOkay(struct Runner *runner)
{
	return (runner->core != NULL);
}

struct CoreError runner_loadProgram(struct Runner *runner, const char *filename)
{
	struct CoreError error = err_noCoreError();

#if defined(__ANDROID__)

	SDL_Storage *title = SDL_OpenTitleStorage(NULL, 0);
	if(title == NULL)
	{
		// SDL_Log("Fail to access storage");
		error = err_makeCoreError(ErrorCouldNotOpenProgram, -1, -1);
	}
	else
	{
		while(!SDL_StorageReady(title))
			SDL_Delay(1);

		uint64_t size = 0;
		if(SDL_GetStorageFileSize(title, "app.rmx", &size) && size > 0)
		{
			char *sourceCode = calloc(1, size + 1);
			if(SDL_ReadStorageFile(title, "app.rmx", sourceCode, size))
			{
				error = core_compileProgram(runner->core, sourceCode, true);
				free(sourceCode);
			}
			else
			{
				// SDL_Log("Fail to read file");
				error = err_makeCoreError(ErrorCouldNotOpenProgram, -1, -1);
			}
		}
		else
		{
			// SDL_Log("Fail to read size");
			error = err_makeCoreError(ErrorCouldNotOpenProgram, -1, -1);
		}
	}

#else

	FILE *file = fopen_utf8(filename, "rb");
	if(file)
	{
		fseek(file, 0, SEEK_END);
		long size = ftell(file);
		fseek(file, 0, SEEK_SET);

		char *sourceCode = calloc(1, size + 1); // +1 for terminator
		if(sourceCode)
		{
			fread(sourceCode, size, 1, file);

			error = core_compileProgram(runner->core, sourceCode, true);
			free(sourceCode);
		}
		else
		{
			error = err_makeCoreError(ErrorOutOfMemory, -1, -1);
		}

		fclose(file);
	}
	else
	{
		error = err_makeCoreError(ErrorCouldNotOpenProgram, -1, -1);
	}

#endif

	return error;
}

/** Called on error */
void interpreterDidFail(void *context, struct CoreError coreError)
{
	struct Runner *runner = context;
	runner->lastRunDidFail = true;
	core_traceError(runner->core, coreError);
}

/** Returns true if the disk is ready, false if not. In case of not, core_diskLoaded must be called when ready. */
bool diskDriveWillAccess(void *context, struct DataManager *diskDataManager)
{
	struct Runner *runner = context;
	if(!runner->messageShownUsingDisk && !usesMainProgramAsDisk())
	{
#ifdef __EMSCRIPTEN__
		overlay_message(runner->core, "NO DISK");
#else
		overlay_message(runner->core, "USING DISK.RMX");
#endif
		runner->messageShownUsingDisk = true;
	}

#ifndef __EMSCRIPTEN__

	char diskFilename[FILENAME_MAX];
	getDiskFilename(diskFilename);

	FILE *file = fopen_utf8(diskFilename, "rb");
	if(file)
	{
		fseek(file, 0, SEEK_END);
		long size = ftell(file);
		fseek(file, 0, SEEK_SET);

		char *sourceCode = calloc(1, size + 1); // +1 for terminator
		if(sourceCode)
		{
			fread(sourceCode, size, 1, file);

			struct CoreError error = data_import(diskDataManager, sourceCode, true);
			free(sourceCode);

			if(error.code != ErrorNone)
			{
				core_traceError(runner->core, error);
			}
		}
		else
		{
			struct TextLib *lib = &runner->core->overlay->textLib;
			txtlib_printText(lib, "NOT ENOUGH MEMORY\n");
		}

		fclose(file);
	}

#endif

	return true;
}

/** Called when a disk data entry was saved */
void diskDriveDidSave(void *context, struct DataManager *diskDataManager)
{
	struct Runner *runner = context;
#ifdef __EMSCRIPTEN__
	overlay_message(runner->core, "NO DISK");
#else
	char *output = data_export(diskDataManager);
	if(output)
	{
		char diskFilename[FILENAME_MAX];
		getDiskFilename(diskFilename);

		FILE *file = fopen_utf8(diskFilename, "wb");
		if(file)
		{
			fwrite(output, 1, strlen(output), file);
			fclose(file);
		}
		else
		{
			struct TextLib *lib = &runner->core->overlay->textLib;
			txtlib_printText(lib, "COULD NOT SAVE:\n");
			txtlib_printText(lib, diskFilename);
			txtlib_printText(lib, "\n");
		}

		free(output);
	}
#endif
}

/** Called when a disk data entry was tried to be saved, but the disk is full */
void diskDriveIsFull(void *context, struct DataManager *diskDataManager)
{
	struct Runner *runner = context;
	overlay_message(runner->core, "DISK IS FULL");
}

/** Called when keyboard or gamepad settings changed */
void controlsDidChange(void *context, struct ControlsInfo controlsInfo)
{
	struct Runner *runner = context;

	if(controlsInfo.keyboardMode == KeyboardModeOn ||
	   (controlsInfo.keyboardMode == KeyboardModeOptional && !SDL_HasScreenKeyboardSupport()))
	{
		if(!SDL_TextInputActive(window))
		{
			SDL_StartTextInput(window);
		}
	}
	else if(SDL_TextInputActive(window))
	{
		SDL_StopTextInput(window);
	}
	setMouseEnabled(true);

	haptic_play(controlsInfo.hapticMode);
}

/** Called when persistent RAM will be accessed the first time */
void persistentRamWillAccess(void *context, uint8_t *destination, int size)
{
#ifndef __EMSCRIPTEN__
	char ramFilename[FILENAME_MAX];
	getRamFilename(ramFilename);

	FILE *file = fopen_utf8(ramFilename, "rb");
	if(file)
	{
		fread(destination, sizeof(uint8_t), size, file);
		fclose(file);
	}
#endif
}

/** Called when persistent RAM should be saved */
void persistentRamDidChange(void *context, uint8_t *data, int size)
{
#ifndef __EMSCRIPTEN__
	struct Runner *runner = context;

	char ramFilename[FILENAME_MAX];
	getRamFilename(ramFilename);

	FILE *file = fopen_utf8(ramFilename, "wb");
	if(file)
	{
		fwrite(data, 1, size, file);
		fclose(file);
	}
	else
	{
		struct TextLib *lib = &runner->core->overlay->textLib;
		txtlib_printText(lib, "COULD NOT SAVE:\n");
		txtlib_printText(lib, ramFilename);
		txtlib_printText(lib, "\n");
	}
#endif
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


#if SCREENSHOTS

#include <stdlib.h>
#include <string.h>
#include <time.h>

#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION

static bool writePng(const char *filename, int width, int height, const uint32_t *pixels, int pitch, int scale)
{
	// pitch is the source row stride in bytes, which is not always width * 4:
	// SDL_LockTexture pads rows (Direct3D on Windows notably)
	const int srcWidth = pitch / (int)sizeof(uint32_t);

	uint8_t *data = malloc(width * height * 3 * scale * scale);
	if(!data)
	{
		return false;
	}

	int i = 0;
	for(int y = 0; y < height; y++)
	{
		for(int ys = 0; ys < scale; ys++)
		{
			for(int x = 0; x < width; x++)
			{
				uint32_t pixel = pixels[y * srcWidth + x];
#if ABGR
				uint8_t r = (pixel) & 0xFF;
				uint8_t g = (pixel >> 8) & 0xFF;
				uint8_t b = (pixel >> 16) & 0xFF;
#else
				uint8_t r = (pixel >> 16) & 0xFF;
				uint8_t g = (pixel >> 8) & 0xFF;
				uint8_t b = (pixel) & 0xFF;
#endif
				for(int xs = 0; xs < scale; xs++)
				{
					data[i++] = r;
					data[i++] = g;
					data[i++] = b;
				}
			}
		}
	}

	int result = stbi_write_png(filename, width * scale, height * scale, 3, data, width * 3 * scale);
	free(data);

	return (result != 0);
}

bool screenshot_save(uint32_t *pixels, int pitch, int scale)
{
	char filename[FILENAME_MAX];

	desktop_path(filename, FILENAME_MAX);
	size_t len = strlen(filename);

	time_t rawtime;
	time(&rawtime);
	struct tm *timeinfo = localtime(&rawtime);
	strftime(&filename[len], FILENAME_MAX - len - 1, "LowRes NX %Y-%m-%d %H_%M_%S.png", timeinfo);
	return writePng(filename, SCREEN_WIDTH, SCREEN_HEIGHT, pixels, pitch, scale);
}

bool screenshot_saveThumbnail(const char *filename, uint32_t *pixels, int pitch)
{
	return writePng(filename, ICON_WIDTH, ICON_HEIGHT, pixels, pitch, 1);
}

#endif
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.


#include <string.h>

const char *optionYes = "yes";
const char *optionNo = "no";

bool settings_filename(char *destination);
void settings_setParameter(struct Parameters *parameters, const char *key, const char *value);
void settings_saveAs(struct Settings *settings, const char *filename);

#if defined(__ANDROID__) || defined(_WIN32)
void settings_init(struct Settings *settings, char *filenameOut, int argc, char *argv[])
#else
void settings_init(struct Settings *settings, char *filenameOut, int argc, const char *argv[])
#endif
{
	memset(settings, 0, sizeof(struct Settings));

#if SETTINGS_FILE

	// load settings file

	char filename[FILENAME_MAX];
	if(settings_filename(filename))
	{
		FILE *file = fopen_utf8(filename, "r");
		if(file)
		{
			char line[FILENAME_MAX];
			while(fgets(line, FILENAME_MAX, file))
			{
				if(line[0] != '#')
				{
					char *space = strchr(line, ' ');
					if(space)
					{
						*space = 0; // separate into two strings
						char *value = space + 1;

						// remove EOL characters
						char *eolChar = strchr(value, '\n');
						if(eolChar)
						{
							*eolChar = 0;
						}
						eolChar = strchr(value, '\r');
						if(eolChar)
						{
							*eolChar = 0;
						}

						if(strcmp(line, "tool") == 0)
						{
							settings_addTool(settings, value);
						}
						else
						{
							settings_setParameter(&settings->file, line, value);
						}
					}
				}
			}

			fclose(file);
		}
		else
		{
			// write default settings file
			settings_saveAs(settings, filename);
		}

		// copy file parameters to session parameters
		memcpy(&settings->session, &settings->file, sizeof(struct Parameters));
	}

#endif

	// parse arguments

	for(int i = 1; i < argc; i++)
	{
		const char *arg = argv[i];
		if(*arg == '-')
		{
			i++;
			if(i < argc)
			{
				settings_setParameter(&settings->session, arg + 1, argv[i]);
			}
			else
			{
				printf("missing value for parameter %s\n", arg);
			}
		}
		else
		{
			strncpy(filenameOut, arg, FILENAME_MAX - 1);
		}
	}

#ifdef __EMSCRIPTEN__
	settings->session.zoom = 1;
#endif
}

bool settings_filename(char *destination)
{
#if SETTINGS_FILE
	char *prefPath = SDL_GetPrefPath("martin_mauchauffee", "LowResRMX");
	if(prefPath)
	{
		strncpy(destination, prefPath, FILENAME_MAX - 1);
		strncat(destination, "settings.txt", FILENAME_MAX - 1);
		SDL_free((void *)prefPath);
		return true;
	}
#endif
	return false;
}

void settings_setParameter(struct Parameters *parameters, const char *key, const char *value)
{
	if(false)
	{

	}
#if HARNESS_TESTS
	else if(strcmp(key, "test") == 0)
	{
		parameters->test = true;
		strncpy(parameters->testPath, value, FILENAME_MAX - 1);
	}
#endif
// 	else if(strcmp(key, "fullscreen") == 0)
// 	{
// 		if(strcmp(value, optionYes) == 0)
// 		{
// 			parameters->fullscreen = true;
// 		}
// 		else if(strcmp(value, optionNo) == 0)
// 		{
// 			parameters->fullscreen = false;
// 		}
// 	}
// 	else if(strcmp(key, "disabledev") == 0)
// 	{
// 		if(strcmp(value, optionYes) == 0)
// 		{
// 			parameters->disabledev = true;
// 		}
// 		else if(strcmp(value, optionNo) == 0)
// 		{
// 			parameters->disabledev = false;
// 		}
// 	}
// 	else if(strcmp(key, "mapping") == 0)
// 	{
// 		int i = SDL_atoi(value);
// 		if(i >= 0 && i <= 1)
// 		{
// 			parameters->mapping = i;
// 		}
// 	}
// 	else if(strcmp(key, "disabledelay") == 0)
// 	{
// 		if(strcmp(value, optionYes) == 0)
// 		{
// 			parameters->disabledelay = true;
// 		}
// 		else if(strcmp(value, optionNo) == 0)
// 		{
// 			parameters->disabledelay = false;
// 		}
// 	}
// 	else if(strcmp(key, "zoom") == 0)
// 	{
// 		int i = SDL_atoi(value);
// 		if(i >= 0 && i <= 3)
// 		{
// #ifdef __EMSCRIPTEN__
// 			parameters->zoom = 1;
// #else
// 			parameters->zoom = i;
// #endif
// 		}
// 	}
	else
	{
		printf("unknown parameter %s\n", key);
	}
}

void settings_save(struct Settings *settings)
{
#if SETTINGS_FILE
	char filename[FILENAME_MAX];
	if(settings_filename(filename))
	{
		settings_saveAs(settings, filename);
	}
#endif
}

void settings_saveAs(struct Settings *settings, const char *filename)
{
#if SETTINGS_FILE
	FILE *file = fopen_utf8(filename, "w");
	if(file)
	{
		// fputs("# Start the application in fullscreen mode.\n# fullscreen yes/no\n", file);
		// fputs("fullscreen ", file);
		// fputs(settings->file.fullscreen ? optionYes : optionNo, file);
		// fputs("\n\n", file);

		// fputs("# Start the application in zoom mode: 0 = pixel perfect, 1 = large, 2 = overscan, 3 = squeeze.\n# zoom "
		// 	"0-3\n",
		// 	file);
		// fprintf(file, "zoom %d\n\n", settings->file.zoom);

		// fputs("# Disable the Development Menu, Esc key quits LowRes NX.\n# disabledev yes/no\n", file);
		// fputs("disabledev ", file);
		// fputs(settings->file.disabledev ? optionYes : optionNo, file);
		// fputs("\n\n", file);

		// fputs("# Set the key mapping. 0 = standard, 1 = GameShell.\n# mapping 0-1\n", file);
		// fprintf(file, "mapping %d\n\n", settings->file.mapping);

		// fputs("# Disable the delay for too short frames.\n# disabledelay yes/no\n", file);
		// fputs("disabledelay ", file);
		// fputs(settings->file.disabledelay ? optionYes : optionNo, file);
		// fputs("\n\n", file);
		fprintf(file, "# Add editor programs for the Development Menu (max %d).\n# tool path/to/my_tool.rmx\n", MAX_TOOLS);
		for(int i = 0; i < settings->numTools; i++)
		{
			fputs("tool ", file);
			fputs(settings->tools[i], file);
			fputs("\n", file);
		}

		fclose(file);
	}
#endif
}

bool settings_addTool(struct Settings *settings, const char *filename)
{
	int index = settings->numTools;
	if(index < MAX_TOOLS)
	{
		strncpy(settings->tools[index], filename, FILENAME_MAX - 1);
		displayName(filename, settings->toolNames[index], TOOL_NAME_SIZE);
		settings->numTools++;
		return true;
	}
	return false;
}

void settings_removeTool(struct Settings *settings, int index)
{
	if(index >= 0 && index < settings->numTools)
	{
		for(int i = index; i < MAX_TOOLS - 1; i++)
		{
			strncpy(settings->tools[i], settings->tools[i + 1], FILENAME_MAX - 1);
			strncpy(settings->toolNames[i], settings->toolNames[i + 1], TOOL_NAME_SIZE - 1);
		}
		settings->tools[MAX_TOOLS - 1][0] = 0;
		settings->toolNames[MAX_TOOLS - 1][0] = 0;
		settings->numTools--;
	}
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#endif

void desktop_path(char *buffer, size_t size)
{
#if defined(__APPLE__) && defined(__MACH__)
	strncpy(buffer, getenv("HOME"), size - 1);
	strncat(buffer, "/Desktop/", size - 1);
#elif defined(_WIN32)
	strncpy(buffer, getenv("USERPROFILE"), size - 1);
	strncat(buffer, "\\Desktop\\", size - 1);
#elif defined(__EMSCRIPTEN__)
	strncpy(buffer, "", size - 1);
#elif defined(__linux__)
	strncpy(buffer, getenv("HOME"), size - 1);
	strncat(buffer, "/Desktop/", size - 1);
#else
#error Not implemented yet
#endif
}

FILE *fopen_utf8(const char *filename, const char *mode)
{
#if defined(_WIN32)
	WCHAR nameW[FILENAME_MAX] = {0};
	WCHAR modeW[16] = {0};
	int len = MultiByteToWideChar(CP_UTF8, 0, filename, -1, nameW, FILENAME_MAX);
	if(len > 0 && MultiByteToWideChar(CP_UTF8, 0, mode, -1, modeW, 16) > 0)
	{
		FILE *ret = NULL;
		if(_wfopen_s(&ret, nameW, modeW) == 0)
			return ret;
	}
	return NULL;
#else
	return fopen(filename, mode);
#endif
}
// Copyright 2016-2024 Timo Kloss
// Copyright 2021-2026 Martin Mauchauffée

// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.

// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:

// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.

#include <string.h>

void displayName(const char *filename, char *destination, size_t size)
{
	memset(destination, 0, size);

	const char *nameStart = filename;
	char *slash = strrchr(filename, PATH_SEPARATOR_CHAR);
	if(slash)
	{
		nameStart = slash + 1;
	}
	strncpy(destination, nameStart, size - 1);

	char *dot = strrchr(nameStart, '.');
	if(dot)
	{
		int dotIndex = (int)(dot - nameStart);
		if(dotIndex < size)
		{
			destination[dotIndex] = 0;
		}
	}
}

bool hasPostfix(const char *string, const char *postfix)
{
	size_t stringLen = strlen(string);
	size_t postfixLen = strlen(postfix);
	if(postfixLen <= stringLen)
	{
		string = string + stringLen - postfixLen;
		return strcmp(string, postfix) == 0;
	}
	return false;
}
