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
#include "CSpaceHttpApi.h"

#ifdef BUILD_SKYLICHT_NETWORK

#include "HttpServer/CHttpServer.h"
#include "Editor/CEditorSetting.h"
#include "Utils/CStringImp.h"
#include <sstream>

namespace Skylicht
{
	namespace Editor
	{
		CSpaceHttpApi::CSpaceHttpApi(GUI::CWindow* window, CEditor* editor) :
			CSpace(window, editor),
			m_logRevision(static_cast<irr::u64>(-1))
		{
			CHttpServer* server = CHttpServer::getInstance();

			GUI::CToolbar* toolbar = new GUI::CToolbar(window);

			GUI::CLabel* label = new GUI::CLabel(toolbar);
			label->setPadding(GUI::SPadding(10.0f, 2.0f, 0.0f, 0.0f));
			label->setString(L"Port: ");
			label->sizeToContents();
			toolbar->addControl(label);

			m_inputPort = new GUI::CNumberInput(toolbar);
			m_inputPort->setWidth(80.0f);
			m_inputPort->setNumberType(GUI::ENumberInputType::Integer);
			m_inputPort->setValue(static_cast<float>(server->getPort()), false);
			m_inputPort->alwayFocusTextbox(true);
			toolbar->addControl(m_inputPort);
			toolbar->addSpace();

			m_btnStart = new GUI::CButton(toolbar);
			m_btnStart->setLabel(L"Start");
			m_btnStart->setWidth(60.0f);
			toolbar->addControl(m_btnStart);

			m_textControl = new GUI::CTextBox(window);
			m_textControl->dock(GUI::EPosition::Fill);
			m_textControl->setWrapMultiline(true);
			m_textControl->showScrollBar(false, true);
			m_textControl->setEditable(false);
			m_textControl->enableDrawTextBox(false);

			auto readPort = [this]()
				{
					std::wistringstream text(m_inputPort->getString());
					int port = 0;
					if (!(text >> port))
						return 0;
					text >> std::ws;
					return text.eof() ? port : 0;
				};
			m_inputPort->OnTextChanged = [server, readPort](GUI::CBase* base)
				{
					int port = readPort();
					if (port >= 1 && port <= 65535)
						server->setPort(port);
				};
			m_btnStart->OnPress = [this, server, readPort](GUI::CBase* base)
				{
					if (server->isRunning())
					{
						server->stop();

						CEditorSetting* setting = CEditorSetting::getInstance();
						setting->StartHttpServer.set(false);
						setting->save();
					}
					else if (server->setPort(readPort()) && server->start())
					{
						CEditorSetting* setting = CEditorSetting::getInstance();
						setting->StartHttpServer.set(true);
						setting->save();
					}
					update();
				};
			update();
		}

		CSpaceHttpApi::~CSpaceHttpApi()
		{

		}

		void CSpaceHttpApi::update()
		{
			CSpace::update();
			CHttpServer* server = CHttpServer::getInstance();
			bool running = server->isRunning();
			m_inputPort->setDisabled(running);
			m_btnStart->setLabel(running ? L"Stop" : L"Start");
			if (running && m_inputPort->getValueInt() != server->getPort())
				m_inputPort->setValue(static_cast<float>(server->getPort()), false);

			if (m_logRevision != server->getLogRevision())
			{
				std::string logs;
				for (const std::string& line : server->getLogs())
				{
					if (!logs.empty())
						logs += '\n';
					logs += line;
				}
				std::wstring text = CStringImp::convertUTF8ToUnicode(logs.c_str());
				m_textControl->setString(text);
				m_textControl->getVerticalScroll()->setScroll(1.0f);
				m_logRevision = server->getLogRevision();
			}
		}
	}
}

#endif
