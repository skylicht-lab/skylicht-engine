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
#include "ServiceUtil.h"

#ifdef BUILD_SKYLICHT_NETWORK

#include "CMemoryWriter.h"
#include "Serializable/CObjectSerializable.h"

namespace Skylicht
{
	namespace Editor
	{
		void getOutputDescription(CHttpRoute* route, CObjectSerializable* outputData)
		{
			if (route == NULL || outputData == NULL)
				return;

			route->Outputs.clear();
			for (u32 i = 0; i < outputData->getNumProperty(); ++i)
			{
				CValueProperty* property = outputData->getPropertyID(i);
				route->Outputs.push_back(property->Name + ": " + property->getUIHeader());
			}
		}

		void setResponse(CHttpResponse& response, CObjectSerializable* object)
		{
			if (object == NULL)
			{
				response.status(500).setBodyText("Cannot serialize a null object");
				return;
			}

			CMemoryWriter* file = new CMemoryWriter();
			io::IXMLWriter* writer = getIrrlichtDevice()->getFileSystem()->createXMLWriter(file);
			if (writer == NULL)
			{
				file->drop();
				response.status(500).setBodyText("Cannot create XML writer");
				return;
			}

			writer->writeXMLHeader();
			object->save(writer);
			writer->drop();

			// Preserve embedded null bytes in the UTF-16LE output.
			response.status(200).setBodyText(std::string(
				reinterpret_cast<const char*>(file->getData()), file->getSize()));
			// The XML BOM identifies the encoding without an HTTP charset parameter.
			response.setParam("Content-Type", "application/xml");
			file->drop();
		}
	}
}

#endif
