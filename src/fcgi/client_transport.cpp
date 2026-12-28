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

#include "client_transport.h"

#include <poll.h>
#include <sys/socket.h>

#include <cerrno>

namespace cvknxd {

bool is_client_disconnected(int fd) {
  if (fd < 0) {
    return false;
  }

  struct pollfd pfd {};
  pfd.fd = fd;
  pfd.events = POLLIN | POLLRDHUP;
  const int rc = ::poll(&pfd, 1, 0);
  if (rc < 0) {
    // EINTR: no verdict yet — treat as still connected, the caller will
    // check again after the next wait slice.
    return errno != EINTR;
  }
  if (rc == 0) {
    return false;
  }

  if ((pfd.revents & (POLLHUP | POLLERR | POLLNVAL)) != 0) {
    return true;
  }
  if ((pfd.revents & POLLRDHUP) != 0) {
    return true;
  }
  if ((pfd.revents & POLLIN) != 0) {
    // Readable: either a pending FastCGI record or EOF.  Only an actual zero
    // byte read means the peer closed; never consume the buffered bytes.
    char probe = 0;
    const ssize_t n = ::recv(fd, &probe, 1, MSG_PEEK | MSG_DONTWAIT);
    if (n == 0) {
      return true;
    }
    if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
      return true;
    }
  }
  return false;
}

}  // namespace cvknxd
