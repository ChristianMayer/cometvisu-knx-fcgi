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

#include <gtest/gtest.h>
#include <sys/socket.h>
#include <unistd.h>

#include "fcgi/client_transport.h"

using namespace cvknxd;

TEST(ClientTransportTest, UnknownFdIsNeverDisconnected) {
  EXPECT_FALSE(is_client_disconnected(-1));
}

TEST(ClientTransportTest, OpenSocketPairIsConnected) {
  int fds[2] = {-1, -1};
  ASSERT_EQ(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);
  EXPECT_FALSE(is_client_disconnected(fds[1]));

  // Data waiting must not be mistaken for a disconnect (non-destructive peek).
  ASSERT_EQ(::send(fds[0], "x", 1, 0), 1);
  EXPECT_FALSE(is_client_disconnected(fds[1]));
  char buf[1] = {};
  ASSERT_EQ(::recv(fds[1], buf, 1, 0), 1);

  ::close(fds[0]);
  ::close(fds[1]);
}

TEST(ClientTransportTest, PeerCloseIsDetected) {
  int fds[2] = {-1, -1};
  ASSERT_EQ(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);
  ASSERT_FALSE(is_client_disconnected(fds[1]));

  ::close(fds[0]);
  EXPECT_TRUE(is_client_disconnected(fds[1]));

  ::close(fds[1]);
}
