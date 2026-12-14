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
#include "CGUIOperations.h"
#include "AIAgent/CMemoryWriter.h"
#include "Editor/SpaceController/CGUIDesignController.h"
#include "Utils/CStringImp.h"

namespace Skylicht
{
	namespace Editor
	{
		static void writeElementHierarchy(io::IXMLWriter* writer, CGUIElement* element)
		{
			std::wstring id = CStringImp::convertUTF8ToUnicode(element->getID());
			std::wstring name = CStringImp::convertUTF8ToUnicode(element->getName());
			std::wstring type = CStringImp::convertUTF8ToUnicode(element->getTypeName());
			writer->writeElement(L"node", false, L"type", type.c_str(), L"name", name.c_str(),
				id.empty() ? NULL : L"id", id.empty() ? NULL : id.c_str(),
				L"visible", element->isVisible() ? L"true" : L"false");
			writer->writeLineBreak();
			for (CGUIElement* child : element->getChilds())
				writeElementHierarchy(writer, child);
			writer->writeClosingTag(L"node");
			writer->writeLineBreak();
		}

		EOperationResult CGUIOperations::getHierarchy(CMemoryWriter& file)
		{
			CGUIDesignController* controller = CGUIDesignController::getInstance();
			Skylicht::CCanvas* canvas = controller ? controller->getCanvas() : NULL;
			if (canvas == NULL || canvas->getRootElement() == NULL)
			{
				return EOperationResult::NotFound;
			}
			io::IXMLWriter* writer = getIrrlichtDevice()->getFileSystem()->createXMLWriter(&file);
			if (writer == NULL)
			{
				return EOperationResult::WriterError;
			}
			writer->writeXMLHeader();
			writeElementHierarchy(writer, canvas->getRootElement());
			writer->drop();
			return EOperationResult::Success;
		}

		CObjectSerializable* CGUIOperations::getElement(const char* id)
		{
			CGUIDesignController* controller = CGUIDesignController::getInstance();
			Skylicht::CCanvas* canvas = controller ? controller->getCanvas() : NULL;
			CGUIElement* object = canvas && canvas->getRootElement() ? canvas->getGUIByID(id) : NULL;
			return object ? object->createSerializable() : NULL;
		}
	}
}
