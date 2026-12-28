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

#include "client_connection.h"

#include <poll.h>

#include <cerrno>

namespace cvknxd {

bool is_fcgi_client_gone(int fd) {
  if (fd < 0) {
    return false;
  }

  struct pollfd pfd {};
  pfd.fd = fd;
  pfd.events = 0;
#ifdef POLLRDHUP
  // Wake up when the peer shuts down its writing side (connection teardown).
  pfd.events |= POLLRDHUP;
#endif

  const int rc = ::poll(&pfd, 1, 0);
  if (rc < 0) {
    // EINTR: state unknown, not an abort.  Any other error means the fd is
    // unusable, which is equivalent to the client being gone.
    return errno != EINTR;
  }
  if (rc == 0) {
    return false;
  }

  return (pfd.revents & (POLLERR | POLLHUP | POLLNVAL
#ifdef POLLRDHUP
                         | POLLRDHUP
#endif
                         )) != 0;
}

}  // namespace cvknxd
