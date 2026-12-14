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
#include "ServiceEditor.h"

#ifdef BUILD_SKYLICHT_NETWORK
#include "ServiceUtil.h"
#include "Operations/CEditorOperations.h"
#include "HttpServer/CHttpServer.h"

namespace Skylicht
{
	namespace Editor
	{
		void initServiceEditor()
		{
			CHttpServer* server = CHttpServer::getInstance();
			if (server == NULL)
				return;

			server->OnBeforeRequest = [](const CHttpRequest& request, CHttpResponse& response)
				{
					std::string path = request.Target.substr(0, request.Target.find('?'));
					if (path == "/" || path == "/editor")
						return true;

					if (CEditorOperations::checkReady() == EOperationResult::Busy)
					{
						response.status(503).setBodyText("Busy: Editor is waiting");
						return false;
					}
					return true;
				};

			CHttpRoute* route = new CHttpRoute("GET", "/editor");
			route->Description = "Get the current editor paths and readiness";
			CDTOEditor outputData;
			getOutputDescription(route, &outputData);
			route->OnResponse = [](const CHttpRequest&, CHttpResponse& response)
				{
					CDTOEditor data;
					CEditorOperations::getEditor(data);
					setResponse(response, &data);
				};

			if (!server->registerRoute(route))
				delete route;
		}
	}
}
#endif
