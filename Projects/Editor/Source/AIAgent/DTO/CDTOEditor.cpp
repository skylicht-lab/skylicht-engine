/*
!@
MIT License

Copyright (c) 2025 Skylicht Technology CO., LTD

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files
(the "Software"), to deal in the Software without restriction, including without limitation the Rights to use, copy, modify,
merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

This file is part of the "Skylicht Engine".
https://github.com/skylicht-lab/skylicht-engine
!#
*/

#include "pch.h"
#include "CDTOEditor.h"

namespace Skylicht
{
	namespace Editor
	{
		CDTOEditor::CDTOEditor() :
			CObjectSerializable("CDTOEditor"),
			ScenePath(this, "ScenePath", ""),
			GuiPath(this, "GuiPath", ""),
			State(this, "State", "Waiting"),
			WaitTask(this, "WaitTask", ""),
			WaitProcess(this, "WaitProcess", 0.0f)
		{
			ScenePath.setUIHeader("Current scene path from Editor. Empty when no scene path is available.");
			GuiPath.setUIHeader("Current GUI save path from Editor. Empty when no GUI path is available.");
			State.setUIHeader("Editor availability: Ready when the editor exists and has no import or waiting dialog; Waiting when either dialog exists or the editor is unavailable.");
			WaitTask.setUIHeader("Caption of the current waiting dialog, or the import dialog if no waiting dialog exists. Empty when Ready or no dialog is available.");
			WaitProcess.setUIHeader("Normalized progress of WaitTask from 0.0 to 1.0, taken from the loading space progress bar. Without detailed progress, 0.0 means unfinished and 1.0 means finished. Defaults to 0.0 when Ready or no loading space is available.");
		}
	}
}
