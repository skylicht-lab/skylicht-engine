/*
!@
MIT License

Copyright (c) 2020 Skylicht Technology CO., LTD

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

#pragma once

#ifdef BUILD_SKYLICHT_NETWORK

#include "Socket/CTCPServer.h"
#include "Utils/CSingleton.h"
#include "CHttpRequest.h"
#include "CHttpRoute.h"
#include <functional>
#include <string>
#include <vector>

namespace Skylicht
{
	namespace Editor
	{
		// Owned and polled by the editor thread, independently of the HttpApi space.
		class CHttpServer : protected Network::CTCPServer
		{
		protected:
			struct SRequest
			{
				enum class EState
				{
					Receiving,
					SendingResponse,
					Idle,
					CloseAfterSend
				};

				CHttpRequest Request;
				EState State = EState::Receiving;
				irr::u64 IdleDeadline = 0;
				std::string Output;
				std::size_t OutputOffset = 0;
			};

			int m_port;
			std::map<irr::u32, SRequest> m_requests;
			std::vector<CHttpRoute*> m_routes;
			std::deque<std::string> m_logs;
			irr::u64 m_logRevision;

			void onReceived(Network::CConnection* connection, CMemoryStream* stream);
			void dispatchRequest(const CHttpRequest& request, CHttpResponse& response);

		public:
			DECLARE_SINGLETON(CHttpServer);

			// Called before dispatch on the editor thread. Return false after setting a response to skip the route.
			std::function<bool(const CHttpRequest&, CHttpResponse&)> OnBeforeRequest;

			CHttpServer();
			~CHttpServer() override;

			// Take ownership on success, including across stop/start. Caller owns rejected routes.
			bool registerRoute(CHttpRoute* route);
			const std::vector<CHttpRoute*>& getRoutes() const { return m_routes; }

			bool setPort(int port);
			int getPort() const { return m_port; }
			bool start();
			void stop();
			bool isRunning() const { return isOpen(); }
			bool update(std::size_t maxReceivePackets = 64, std::size_t maxSendPackets = 64) override;

			// Split multiline messages and retain only the latest 200 lines.
			void writeLog(const std::string& message);
			const std::deque<std::string>& getLogs() const { return m_logs; }
			irr::u64 getLogRevision() const { return m_logRevision; }
		};
	}
}

#endif
