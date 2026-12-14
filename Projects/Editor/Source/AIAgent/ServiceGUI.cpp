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
#include "ServiceGUI.h"

#ifdef BUILD_SKYLICHT_NETWORK
#include "ServiceUtil.h"
#include "CMemoryWriter.h"
#include "HttpServer/CHttpServer.h"
#include "Editor/SpaceController/CGUIDesignController.h"
#include "Operations/CGUIOperations.h"

namespace Skylicht
{
	namespace Editor
	{
		void initServiceGUI()
		{
			CHttpServer* server = CHttpServer::getInstance();
			if (server == NULL)
				return;

			CHttpRoute* route = new CHttpRoute("GET", "/gui");
			route->Description = "Get the current GUI canvas element hierarchy";
			route->Outputs.push_back("200: XML hierarchy of all elements in the current GUI canvas");
			route->Outputs.push_back("404: No current GUI canvas or root element; plain text response");
			route->Outputs.push_back("500: Cannot create XML writer; plain text response");
			route->OnResponse = [](const CHttpRequest&, CHttpResponse& response)
				{
					CMemoryWriter file;
					EOperationResult result = CGUIOperations::getHierarchy(file);
					if (result == EOperationResult::NotFound)
						response.status(404).setBodyText("No current GUI canvas");
					else if (result == EOperationResult::WriterError)
						response.status(500).setBodyText("Cannot create XML writer");
					else
						setResponse(response, &file);
				};

			if (!server->registerRoute(route))
				delete route;

			route = new CHttpRoute("GET", "/gui/png");
			route->Description = "Render the current GUI canvas as a runtime UI preview";
			route->Inputs.push_back("width: Optional integer from 32 to 4096; default 1920");
			route->Inputs.push_back("height: Optional integer from 32 to 4096; default 1980");
			route->Inputs.push_back("scalegui: Optional float from 0 (width) to 1 (height); default 0");
			route->Outputs.push_back("200: Binary image/png at the requested dimensions");
			route->Outputs.push_back("400: Invalid dimensions or scalegui; plain text response");
			route->Outputs.push_back("404: No current GUI canvas or design view; plain text response");
			route->Outputs.push_back("500: Rendering or PNG encoding failed; plain text response");
			route->OnResponse = [](const CHttpRequest& request, CHttpResponse& response)
				{
					int width = 1920;
					int height = 1080;
					float scaleGUI = 0.0f;
					core::dimension2du maxSize = getVideoDriver()->getMaxTextureSize();
					if (!getQueryInt(request, "width", width) || !getQueryInt(request, "height", height) ||
						width < 32 || width > 4096 || height < 32 || height > 4096 ||
						static_cast<u32>(width) > maxSize.Width || static_cast<u32>(height) > maxSize.Height)
					{
						response.status(400).setBodyText("Invalid or unsupported width/height (expected 32..4096)");
						return;
					}
					if (!getQueryFloat(request, "scalegui", scaleGUI) || scaleGUI < 0.0f || scaleGUI > 1.0f)
					{
						response.status(400).setBodyText("Invalid scalegui (expected 0..1)");
						return;
					}
					CGUIDesignController* controller = CGUIDesignController::getInstance();
					CSpaceGUIDesign* space = controller ? controller->getSpaceDesign() : NULL;
					if (!space || !controller->getCanvas())
					{
						response.status(404).setBodyText("No current GUI canvas or design view");
						return;
					}
					video::IImage* image = space->renderImage(width, height, scaleGUI);
					if (!image)
					{
						response.status(500).setBodyText("Cannot render GUI image");
						return;
					}
					CMemoryWriter file("gui.png");
					bool success = getVideoDriver()->writeImageToFile(image, &file);
					image->drop();
					if (success && file.getSize())
						response.setBodyBinary(file.getData(), file.getSize(), "image/png");
					else
						response.status(500).setBodyText("Cannot encode GUI PNG");
				};

			if (!server->registerRoute(route))
				delete route;

			route = new CHttpRoute("GET", "/gui/element");
			route->Description = "Get the serialized GUI element by ID";
			route->Outputs.push_back("200: Serializable XML of the requested GUI element and its properties");
			route->Outputs.push_back("400: Missing, empty or malformed id query parameter; plain text response");
			route->Outputs.push_back("404: No current GUI canvas or root element, or GUI element not found; plain text response");
			route->Outputs.push_back("500: Cannot create serializable data or XML writer; plain text response");
			route->Inputs.push_back("id: Required GUI element ID");
			route->OnResponse = [](const CHttpRequest& request, CHttpResponse& response)
				{
					std::string id;
					if (!request.getQueryParam("id", id) || id.empty())
					{
						response.status(400).setBodyText("Missing or invalid id query parameter");
						return;
					}
					CObjectSerializable* data = CGUIOperations::getElement(id.c_str());
					if (data == NULL)
					{
						response.status(404).setBodyText("GUI element not found");
						return;
					}
					setResponse(response, data);
					delete data;
				};

			if (!server->registerRoute(route))
				delete route;

		}
	}
}
#endif
