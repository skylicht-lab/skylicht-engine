/*
!@
MIT License

Copyright (c) 2026 Skylicht Technology CO., LTD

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
#include "CSceneOperations.h"
#include "AIAgent/CMemoryWriter.h"
#include "Editor/SpaceController/CSceneController.h"
#include "Utils/CStringImp.h"

namespace Skylicht
{
	namespace Editor
	{
		static void writeObjectHierarchy(io::IXMLWriter* writer, CGameObject* object)
		{
			if (object->isEditorObject())
				return;

			std::wstring type = CStringImp::convertUTF8ToUnicode(object->getTypeName());
			std::wstring id = CStringImp::convertUTF8ToUnicode(object->getID().c_str());
			std::wstring templateAsset = CStringImp::convertUTF8ToUnicode(object->getTemplateAsset());

			core::array<core::stringw> names;
			core::array<core::stringw> values;

			auto addProperty = [&](const wchar_t* name, const wchar_t* value)
				{
					names.push_back(name);
					values.push_back(value);
				};

			addProperty(L"type", type.c_str());
			addProperty(L"name", object->getName());
			addProperty(L"id", id.c_str());
			addProperty(L"visible", object->isVisible() ? L"true" : L"false");
			addProperty(L"lock", object->isSelfLock() ? L"true" : L"false");
			addProperty(L"static", object->isStatic() ? L"true" : L"false");

			if (!templateAsset.empty())
				addProperty(L"templateAsset", templateAsset.c_str());

			writer->writeElement(L"node", false, names, values);
			writer->writeLineBreak();
			for (int i = 0; i < object->getComponentCount(); ++i)
			{
				CComponentSystem* comp = object->getComponentByPos(i);
				if (!comp->isSerializable())
					continue;
				std::wstring name = CStringImp::convertUTF8ToUnicode(comp->getTypeName());
				writer->writeElement(L"component", true, L"name", name.c_str());
				writer->writeLineBreak();
			}
			if (object->isContainer())
			{
				CContainerObject* container = static_cast<CContainerObject*>(object);
				for (CGameObject* child : *container->getChilds())
					writeObjectHierarchy(writer, child);
			}
			writer->writeClosingTag(L"node");
			writer->writeLineBreak();
		}

		EOperationResult CSceneOperations::getHierarchy(CMemoryWriter& file)
		{
			CSceneController* controller = CSceneController::getInstance();
			CScene* scene = controller ? controller->getScene() : NULL;
			if (scene == NULL)
			{
				return EOperationResult::NotFound;
			}
			io::IXMLWriter* writer = getIrrlichtDevice()->getFileSystem()->createXMLWriter(&file);
			if (writer == NULL)
			{
				return EOperationResult::WriterError;
			}
			writer->writeXMLHeader();
			writer->writeElement(L"node", false, L"type", L"CScene", L"name", scene->getName());
			writer->writeLineBreak();
			for (int i = 0; i < scene->getZoneCount(); ++i)
				writeObjectHierarchy(writer, scene->getZone(i));
			writer->writeClosingTag(L"node");
			writer->writeLineBreak();
			writer->drop();
			return EOperationResult::Success;
		}

		CObjectSerializable* CSceneOperations::getGameObject(const char* id)
		{
			CSceneController* controller = CSceneController::getInstance();
			CScene* scene = controller ? controller->getScene() : NULL;
			CGameObject* object = scene ? scene->searchObjectInChildByID(id) : NULL;
			for (CGameObject* parent = object; parent != NULL; parent = parent->getParent())
			{
				if (parent->isEditorObject())
				{
					object = NULL;
					break;
				}
			}
			return object ? object->createSerializable() : NULL;
		}
	}
}
