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

// Unit tests for is_fcgi_client_gone(): detecting a FastCGI client abort
// while a long-poll handler is blocked.

#include <gtest/gtest.h>
#include <sys/socket.h>
#include <unistd.h>

#include "fcgi/client_connection.h"

using namespace cvknxd;

namespace {

class ClientConnectionTest : public ::testing::Test {
public:
  void SetUp() override { ASSERT_EQ(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds_), 0); }

  void TearDown() override {
    for (int& fd : fds_) {
      if (fd >= 0) {
        ::close(fd);
        fd = -1;
      }
    }
  }

protected:
  // fds_[0] is the "backend" end (the FCGI ipcFd), fds_[1] the proxy/client end.
  int fds_[2] = {-1, -1};
};

}  // namespace

TEST_F(ClientConnectionTest, OpenConnectionIsNotGone) {
  EXPECT_FALSE(is_fcgi_client_gone(fds_[0]));
}

// Critical: after FCGX_Accept_r() the kernel socket buffer can still contain
// the request's FCGI_STDIN end record.  Pending protocol bytes must NOT be
// mistaken for a disconnect, otherwise every long-poll would abort instantly.
TEST_F(ClientConnectionTest, PendingProtocolBytesAreNotAGoneClient) {
  const char stdin_end_record[] = {0x01, 0x05, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00};
  ASSERT_EQ(::send(fds_[1], stdin_end_record, sizeof(stdin_end_record), 0),
            static_cast<ssize_t>(sizeof(stdin_end_record)));

  EXPECT_FALSE(is_fcgi_client_gone(fds_[0]));
}

TEST_F(ClientConnectionTest, ClosedPeerIsDetectedEvenWithPendingBytes) {
  const char stdin_end_record[] = {0x01, 0x05, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00};
  ASSERT_EQ(::send(fds_[1], stdin_end_record, sizeof(stdin_end_record), 0),
            static_cast<ssize_t>(sizeof(stdin_end_record)));
  ::close(fds_[1]);
  fds_[1] = -1;

  EXPECT_TRUE(is_fcgi_client_gone(fds_[0]));
}

TEST_F(ClientConnectionTest, ClosedPeerWithNoPendingBytesIsDetected) {
  ::close(fds_[1]);
  fds_[1] = -1;

  EXPECT_TRUE(is_fcgi_client_gone(fds_[0]));
}

TEST(ClientConnectionStandaloneTest, InvalidFdIsNotReportedAsGone) {
  EXPECT_FALSE(is_fcgi_client_gone(-1));
}
