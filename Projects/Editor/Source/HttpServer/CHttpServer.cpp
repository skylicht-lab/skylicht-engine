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

#include "pch.h"
#include "CHttpServer.h"
#include "CHttpResponse.h"

#ifdef BUILD_SKYLICHT_NETWORK

#include "Utils/CMemoryStream.h"
#include "Utils/CDateTimeUtils.h"
#include <sstream>
#include <exception>
#include <algorithm>

namespace Skylicht
{
	namespace Editor
	{
		IMPLEMENT_SINGLETON(CHttpServer);

		CHttpServer::CHttpServer() :
			m_port(9090),
			m_logRevision(0)
		{
			OnReceived = [this](Network::CConnection* connection, CMemoryStream* stream)
				{
					onReceived(connection, stream);
				};
			OnDisconnected = [this](Network::CConnection* connection, Network::CBaseSocket::EDisconnectReason reason)
				{
					writeLog("Close connection " + std::to_string(connection->getID()));
					m_requests.erase(connection->getID());
				};

			CHttpRoute* route = new CHttpRoute("GET", "/");
			route->Description = "List the registered editor APIs as Markdown documentation.";
			route->Outputs.push_back("Markdown text describing each route, its inputs and its outputs.");
			route->OnResponse = [this](const CHttpRequest&, CHttpResponse& response)
				{
					std::vector<CHttpRoute*> routes = m_routes;
					std::sort(routes.begin(), routes.end(), [](const CHttpRoute* a, const CHttpRoute* b)
						{
							if (a->getPath() == b->getPath())
								return a->getMethod() < b->getMethod();
							return a->getPath() < b->getPath();
						});

					std::ostringstream document;
					document << "# Skylicht Editor HTTP API\n\n";
					for (const CHttpRoute* api : routes)
					{
						document << "## " << api->getMethod() << " " << api->getPath() << "\n\n";
						if (!api->Description.empty())
							document << api->Description << "\n\n";

						if (!api->Inputs.empty())
						{
							document << "### Inputs\n\n";
							for (const std::string& input : api->Inputs)
								document << "- " << input << "\n";
							document << "\n";
						}

						document << "### Outputs\n\n";
						if (api->Outputs.empty())
							document << "No output description provided.\n";
						else
						{
							for (const std::string& output : api->Outputs)
								document << "- " << output << "\n";
						}
						document << "\n\n";
					}
					response.status(200).setBodyText(document.str());
					response.setParam("Content-Type", "text/markdown; charset=utf-8");
				};
			registerRoute(route);
		}

		CHttpServer::~CHttpServer()
		{
			stop();
			for (CHttpRoute* route : m_routes)
				delete route;
			m_routes.clear();
		}

		bool CHttpServer::registerRoute(CHttpRoute* route)
		{
			if (!route || route->getMethod().empty() || route->getPath().empty() ||
				route->getPath()[0] != '/' || route->getPath().find_first_of("?# \t\r\n") != std::string::npos)
			{
				writeLog("Invalid HTTP route. Provide a method and a path without a query string.");
				return false;
			}
			for (const auto& existing : m_routes)
			{
				if (existing->getMethod() == route->getMethod() && existing->getPath() == route->getPath())
				{
					writeLog("HTTP route already registered: " + route->getMethod() + " " + route->getPath());
					return false;
				}
			}
			m_routes.push_back(route);
			return true;
		}

		void CHttpServer::dispatchRequest(const CHttpRequest& request, CHttpResponse& response)
		{
			std::string path = request.Target.substr(0, request.Target.find('?'));
			std::string allow;
			for (const auto& route : m_routes)
			{
				if (route->getPath() != path)
					continue;
				if (route->getMethod() != request.Method)
				{
					if (!allow.empty())
						allow += ", ";
					allow += route->getMethod();
					continue;
				}
				// Copy the callback so it can register routes or replace itself safely.
				auto callback = route->OnResponse;
				if (!callback)
				{
					response.status(501).setBodyText("route handler not implemented");
					return;
				}
				try
				{
					callback(request, response);
				}
				catch (const std::exception& error)
				{
					writeLog("HTTP route failed: " + request.Method + " " + path + ": " + error.what());
					response = CHttpResponse();
					response.status(500).setBodyText("internal server error");
				}
				catch (...)
				{
					writeLog("HTTP route failed: " + request.Method + " " + path);
					response = CHttpResponse();
					response.status(500).setBodyText("internal server error");
				}
				return;
			}
			if (allow.empty())
				response.status(404).setBodyText("not found");
			else
				response.status(405).setBodyText("method not allowed").setParam("Allow", allow);
		}

		bool CHttpServer::setPort(int port)
		{
			if (isRunning())
				return false;
			if (port < 1 || port > 65535)
			{
				writeLog("Invalid port. Enter a value from 1 to 65535.");
				return false;
			}
			m_port = port;
			return true;
		}

		bool CHttpServer::start()
		{
			if (isRunning())
				return true;
			if (!open(static_cast<irr::u16>(m_port)))
			{
				writeLog("Failed to start HTTP server on port " + std::to_string(m_port) +
					" (socket error " + std::to_string(getLastError()) + ").");
				return false;
			}
			writeLog("HTTP server started on port " + std::to_string(m_port) + ".");
			return true;
		}

		void CHttpServer::stop()
		{
			bool running = isRunning();
			close();
			m_requests.clear();
			if (running)
				writeLog("HTTP server stopped.");
		}

		bool CHttpServer::update(std::size_t maxReceivePackets, std::size_t maxSendPackets)
		{
			if (!isRunning())
				return false;
			// Feed bounded chunks into the TCP queue (4 MB total), preserving response order.
			for (auto& item : m_requests)
			{
				SRequest& request = item.second;
				if (request.OutputOffset < request.Output.size())
				{
					std::size_t size = std::min<std::size_t>(1024 * 1024, request.Output.size() - request.OutputOffset);
					if (send(item.first, request.Output.data() + request.OutputOffset, size))
						request.OutputOffset += size;
					if (request.OutputOffset == request.Output.size())
					{
						request.Output.clear();
						request.OutputOffset = 0;
					}
				}
			}
			bool result = CTCPServer::update(maxReceivePackets, maxSendPackets);

			// Keep-alive starts only after every queued response has been flushed.
			const irr::u64 now = CDateTimeUtils::getTimeBySecond();
			std::vector<irr::u32> finished;
			for (auto& request : m_requests)
			{
				bool pending = false;
				for (const auto& packet : m_queue)
				{
					if (packet.ConnectionID == request.first)
					{
						pending = true;
						break;
					}
				}
				if (pending || !request.second.Output.empty())
					continue;
				SRequest& state = request.second;
				if (state.State == SRequest::EState::CloseAfterSend)
				{
					finished.push_back(request.first);
					continue;
				}
				if (state.State == SRequest::EState::SendingResponse)
				{
					state.State = SRequest::EState::Receiving;
					if (!state.Request.hasPendingData())
					{
						state.State = SRequest::EState::Idle;
						// Round up one tick so the second-resolution clock cannot close early.
						state.IdleDeadline = now + 5 + 1;
					}
				}
				if (state.State == SRequest::EState::Idle && now >= state.IdleDeadline)
					finished.push_back(request.first);
			}
			for (irr::u32 id : finished)
				removeConnection(id);
			return result;
		}

		void CHttpServer::onReceived(Network::CConnection* connection, CMemoryStream* stream)
		{
			irr::u32 id = connection->getID();
			SRequest& request = m_requests[id];
			if (request.State == SRequest::EState::CloseAfterSend)
				return;
			request.State = SRequest::EState::Receiving;
			CHttpRequest& httpRequest = request.Request;
			CHttpRequest::EParseResult result = httpRequest.append(
				reinterpret_cast<const char*>(stream->getData()), stream->getSize());
			while (result != CHttpRequest::EParseResult::Incomplete)
			{
				CHttpResponse response;
				bool valid = result == CHttpRequest::EParseResult::Complete;
				if (result == CHttpRequest::EParseResult::HeaderTooLarge)
					response.status(431).setBodyText("request header too large");
				else if (result == CHttpRequest::EParseResult::BodyTooLarge)
					response.status(413).setBodyText("request body too large");
				else if (!valid)
					response.status(400).setBodyText("bad request");
				else
				{
					try
					{
						// Copy the middleware so it can replace itself safely.
						auto callback = OnBeforeRequest;
						bool proceed = !callback || callback(httpRequest, response);
						if (!getConnection(id))
							return;
						if (proceed)
							dispatchRequest(httpRequest, response);
					}
					catch (const std::exception& error)
					{
						writeLog(std::string("HTTP middleware failed: ") + error.what());
						response = CHttpResponse();
						response.status(500).setBodyText("internal server error");
					}
					catch (...)
					{
						writeLog("HTTP middleware failed");
						response = CHttpResponse();
						response.status(500).setBodyText("internal server error");
					}
				}

				// A route callback may stop the server and invalidate the connection state.
				if (!getConnection(id))
					return;

				request.State = !valid || !httpRequest.KeepAlive ?
					SRequest::EState::CloseAfterSend : SRequest::EState::SendingResponse;
				response.setParam("Connection", request.State == SRequest::EState::CloseAfterSend ? "close" : "keep-alive");
				if (request.State != SRequest::EState::CloseAfterSend)
					response.setParam("Keep-Alive", "timeout=5");
				writeLog(httpRequest.Method + " " + httpRequest.Target + " -> " + response.getStatusText() + " -> " + std::to_string(id));
				// HEAD responses carry headers only, even for an unsupported method.
				request.Output += response.build(httpRequest.Method != "HEAD");
				if (request.State == SRequest::EState::CloseAfterSend)
					return;
				// Keep pipelined response order and retain any incomplete next request.
				result = httpRequest.next();
			}
		}

		void CHttpServer::writeLog(const std::string& message)
		{
			std::istringstream stream(message);
			std::string line;
			while (std::getline(stream, line))
			{
				if (!line.empty() && line.back() == '\r')
					line.pop_back();
				m_logs.push_back(line);
				if (m_logs.size() > 200)
					m_logs.pop_front();
				++m_logRevision;
			}
		}
	}
}

#endif
