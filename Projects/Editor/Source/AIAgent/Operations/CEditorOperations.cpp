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
#include "CEditorOperations.h"
#include "Editor/CEditor.h"
#include "Editor/Space/CSpaceLoading.h"
#include "Editor/SpaceController/CSceneController.h"
#include "Editor/SpaceController/CGUIDesignController.h"
#include "Utils/CStringImp.h"

namespace Skylicht
{
	namespace Editor
	{
		EOperationResult CEditorOperations::checkReady()
		{
			CEditor* editor = CEditor::getInstance();
			return editor && editor->isWaiting() ? EOperationResult::Busy : EOperationResult::Success;
		}

		void CEditorOperations::getEditor(CDTOEditor& data)
		{
			CSceneController* scene = CSceneController::getInstance();
			CGUIDesignController* gui = CGUIDesignController::getInstance();
			CEditor* editor = CEditor::getInstance();

			data.ScenePath.set(scene ? scene->getScenePath() : "");
			data.GuiPath.set(gui ? gui->getSaveGUIPath() : "");
			data.State.set(editor && !editor->isWaiting() ? "Ready" : "Waiting");
			data.WaitProcess.set(0.0f);
			data.WaitTask.set("");
			if (editor && editor->isWaiting())
			{
				data.WaitTask.set(CStringImp::convertUnicodeToUTF8(editor->getWaitingTask().c_str()));
				CSpaceLoading* loading = dynamic_cast<CSpaceLoading*>(editor->getWaitingSpace());
				if (loading)
				{
					float percent = loading->getPercent();
					data.WaitProcess.set(percent >= 0.0f ? (percent <= 1.0f ? percent : 1.0f) : 0.0f);
				}
			}
		}
	}
}
