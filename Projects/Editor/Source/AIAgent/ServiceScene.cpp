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
#include "ServiceScene.h"

#ifdef BUILD_SKYLICHT_NETWORK
#include "ServiceUtil.h"
#include "CMemoryWriter.h"
#include "HttpServer/CHttpServer.h"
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
				std::wstring name = CStringImp::convertUTF8ToUnicode(object->getComponentByPos(i)->getTypeName());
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

		void initServiceScene()
		{
			CHttpServer* server = CHttpServer::getInstance();
			if (server == NULL)
				return;

			CHttpRoute* route = new CHttpRoute("GET", "/scene");
			route->Description = "Get the current scene hierarchy with zones, GameObjects and component names";
			route->Outputs.push_back("200: XML hierarchy of all non-editor objects in the current scene, including zones, GameObjects and component names");
			route->Outputs.push_back("404: No current scene; plain text response");
			route->Outputs.push_back("500: Cannot create XML writer; plain text response");
			route->OnResponse = [](const CHttpRequest&, CHttpResponse& response)
				{
					CSceneController* controller = CSceneController::getInstance();
					CScene* scene = controller ? controller->getScene() : NULL;
					if (scene == NULL)
					{
						response.status(404).setBodyText("No current scene");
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
					writer->writeElement(L"node", false, L"type", L"CScene", L"name", scene->getName());
					writer->writeLineBreak();
					for (int i = 0; i < scene->getZoneCount(); ++i)
						writeObjectHierarchy(writer, scene->getZone(i));
					writer->writeClosingTag(L"node");
					writer->writeLineBreak();
					writer->drop();
					setResponse(response, file);
					file->drop();
				};

			if (!server->registerRoute(route))
				delete route;

			route = new CHttpRoute("GET", "/scene/png");
			route->Description = "Render the current scene with EditorCamera to PNG";
			route->Inputs.push_back("width: Optional integer from 32 to 4096; default 1024");
			route->Inputs.push_back("height: Optional integer from 32 to 4096; default 768");
			route->Outputs.push_back("200: Binary image/png at the requested dimensions");
			route->Outputs.push_back("400: Invalid or unsupported dimensions; plain text response");
			route->Outputs.push_back("404: No current scene or scene view; plain text response");
			route->Outputs.push_back("500: Rendering or PNG encoding failed; plain text response");
			route->OnResponse = [](const CHttpRequest& request, CHttpResponse& response)
				{
					int width = 1024;
					int height = 768;
					core::dimension2du maxSize = getVideoDriver()->getMaxTextureSize();
					if (!getQueryInt(request, "width", width) || !getQueryInt(request, "height", height) ||
						width < 32 || width > 4096 || height < 32 || height > 4096 ||
						static_cast<u32>(width) > maxSize.Width || static_cast<u32>(height) > maxSize.Height)
					{
						response.status(400).setBodyText("Invalid or unsupported width/height (expected 32..4096)");
						return;
					}
					CSceneController* controller = CSceneController::getInstance();
					CSpaceScene* space = controller ? controller->getSpaceScene() : NULL;
					if (!space || !controller->getScene())
					{
						response.status(404).setBodyText("No current scene or scene view");
						return;
					}
					video::IImage* image = space->renderImage(width, height);
					if (!image)
					{
						response.status(500).setBodyText("Cannot render scene image");
						return;
					}
					CMemoryWriter file("scene.png");
					bool success = getVideoDriver()->writeImageToFile(image, &file);
					image->drop();
					if (success && file.getSize())
						response.setBodyBinary(file.getData(), file.getSize(), "image/png");
					else
						response.status(500).setBodyText("Cannot encode scene PNG");
				};

			if (!server->registerRoute(route))
				delete route;

			route = new CHttpRoute("GET", "/scene/gameobject");
			route->Description = "Get the serialized GameObject by ID";
			route->Outputs.push_back("200: Serializable XML of the requested GameObject, including its properties and serializable components");
			route->Outputs.push_back("400: Missing, empty or malformed id query parameter; plain text response");
			route->Outputs.push_back("404: No current scene, GameObject not found or belongs to an editor-only hierarchy; plain text response");
			route->Outputs.push_back("500: Cannot create serializable data or XML writer; plain text response");
			route->Inputs.push_back("id: Required GameObject ID");
			route->OnResponse = [](const CHttpRequest& request, CHttpResponse& response)
				{
					std::string id;
					if (!request.getQueryParam("id", id) || id.empty())
					{
						response.status(400).setBodyText("Missing or invalid id query parameter");
						return;
					}
					CSceneController* controller = CSceneController::getInstance();
					CScene* scene = controller ? controller->getScene() : NULL;
					CGameObject* object = scene ? scene->searchObjectInChildByID(id.c_str()) : NULL;
					for (CGameObject* parent = object; parent != NULL; parent = parent->getParent())
					{
						if (parent->isEditorObject())
						{
							object = NULL;
							break;
						}
					}
					if (object == NULL)
					{
						response.status(404).setBodyText("GameObject not found");
						return;
					}
					CObjectSerializable* data = object->createSerializable();
					setResponse(response, data);
					delete data;
				};

			if (!server->registerRoute(route))
				delete route;

		}
	}
}
#endif
