// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Commands for scripts and agents through The Elder Python Scrolls (SPF), docs/REMOTE.md.
// Optional: without SPF nobody answers the request and nothing else happens.
namespace FluggegecheimenPanel::SpfBridge
{
    void Request();                                              // main thread, at kDataLoaded
    void OnMessage(SKSE::MessagingInterface::Message* message);  // from any plugin
}
