// Copyright (C) 2026 Christian Mayer and the CometVisu contributors
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

/**
 * @file client_transport.h
 * @brief Helpers for inspecting the FastCGI client transport connection.
 *
 * A pending long-poll must release its worker as soon as the client goes
 * away.  FastCGI does not offer a transport-close callback, so the handler
 * checks the client socket directly between short wait slices.
 */

#pragma once

namespace cvknxd {

/// @brief Check without blocking whether the client connection is gone.
///
/// Works for the FastCGI upstream connection accepted by FcgiServer (a Unix
/// or TCP socket).  A negative fd means "unknown transport" (for example in
/// spawn-fcgi mode) and is reported as *not* disconnected, so callers keep
/// their normal timeout behaviour.
///
/// The check is non-destructive: it uses poll() and a MSG_PEEK read, so a
/// request body still sitting in the socket buffer is not consumed.
///
/// @param fd Client connection fd, or -1 if unavailable.
/// @return true if the peer closed the connection or the socket errored.
[[nodiscard]] bool is_client_disconnected(int fd);

}  // namespace cvknxd
