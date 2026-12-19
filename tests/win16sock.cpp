// win16sock.cpp - the socket classes on 16-bit Windows, over WINSOCK.DLL
// (Windows Sockets 1.1), on the loopback interface in one task:
// AfxSocketInit, a listening CAsyncSocket with OnAccept, a connection
// with OnConnect, data with OnReceive, the address functions, a blocking
// CSocket connection, CArchive through a CSocketFile, a datagram, and
// IPv6, which WINSOCK.DLL does not have. It prints ALL PASSED when each
// step worked, because Wine gives the exit code 0 whatever a 16-bit
// program returns.
#include <afxsock.h>
#include <afxwin.h>
#include <stdio.h>
#include <string.h>

static int g_failures = 0;
#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                   \
      g_failures++;                                                            \
    }                                                                          \
  } while (0)

/// Records each event that a socket receives.
class CEventSocket : public CAsyncSocket {
public:
  int m_nAccept, m_nConnect, m_nReceive, m_nSend, m_nClose;
  int m_nConnectError;
  CEventSocket()
      : m_nAccept(0), m_nConnect(0), m_nReceive(0), m_nSend(0), m_nClose(0),
        m_nConnectError(-1) {}

protected:
  /// Counts a connection that waits for Accept.
  virtual void OnAccept(int) { m_nAccept++; }
  /// Counts the end of a connect and keeps its error code.
  virtual void OnConnect(int nErrorCode) {
    m_nConnect++;
    m_nConnectError = nErrorCode;
  }
  /// Counts data that is ready to read.
  virtual void OnReceive(int) { m_nReceive++; }
  /// Counts room to send.
  virtual void OnSend(int) { m_nSend++; }
  /// Counts the close of the other end.
  virtual void OnClose(int) { m_nClose++; }
};

/// Dispatches the task's messages until *pnCount is not 0 or about two
/// seconds go by. Returns TRUE if the count changed.
static BOOL PumpUntil(const int *pnCount) {
  DWORD dwStart = ::GetTickCount();
  while (*pnCount == 0 && ::GetTickCount() - dwStart < 2000) {
    MSG msg;
    if (::PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
      ::TranslateMessage(&msg);
      ::DispatchMessage(&msg);
    } else {
      ::Yield();
    }
  }
  return *pnCount != 0;
}

/// Runs each step and prints the result.
static void RunTests() {
  WSADATA wsa;
  CHECK(AfxSocketInit(&wsa));
  CHECK(LOBYTE(wsa.wVersion) == 1 && HIBYTE(wsa.wVersion) == 1);

  // A listening socket on any port of the loopback interface.
  CEventSocket server;
  CHECK(server.Create(0, SOCK_STREAM,
                      FD_READ | FD_WRITE | FD_OOB | FD_ACCEPT | FD_CONNECT |
                          FD_CLOSE,
                      "127.0.0.1"));
  CHECK(server.Listen());
  CString strAddr;
  UINT nPort = 0;
  CHECK(server.GetSockName(strAddr, nPort));
  CHECK(strAddr == "127.0.0.1");
  CHECK(nPort != 0);
  CHECK(server.GetSockNameEx(strAddr, nPort) && strAddr == "127.0.0.1");

  // A connection with events.
  CEventSocket client;
  CHECK(client.Create());
  if (!client.Connect("127.0.0.1", nPort))
    CHECK(client.GetLastError() == WSAEWOULDBLOCK);
  CHECK(PumpUntil(&server.m_nAccept));
  CEventSocket peer;
  CHECK(server.Accept(peer));
  CHECK(PumpUntil(&client.m_nConnect));
  CHECK(client.m_nConnectError == 0);
  UINT nPeerPort = 0;
  CHECK(peer.GetPeerName(strAddr, nPeerPort) && strAddr == "127.0.0.1");

  // Data from the accepted socket to the client.
  CHECK(peer.Send("hello", 5) == 5);
  CHECK(PumpUntil(&client.m_nReceive));
  char buf[16];
  memset(buf, 0, sizeof(buf));
  CHECK(client.Receive(buf, sizeof(buf)) == 5);
  CHECK(strcmp(buf, "hello") == 0);

  // The close of one end.
  client.Close();
  CHECK(PumpUntil(&peer.m_nClose));
  peer.Close();

  // A blocking CSocket connection, and a CArchive through a CSocketFile.
  CSocket blocking;
  CHECK(blocking.Create());
  CHECK(blocking.Connect("127.0.0.1", nPort));
  CHECK(PumpUntil(&server.m_nAccept));
  CSocket peer2;
  CHECK(server.Accept(peer2));
  {
    CSocketFile fileOut(&blocking);
    CArchive arOut(&fileOut, CArchive::store);
    arOut << CString("over the archive") << (DWORD)0x12345678;
    arOut.Close();
  }
  {
    CSocketFile fileIn(&peer2);
    CArchive arIn(&fileIn, CArchive::load);
    CString str;
    DWORD dw = 0;
    arIn >> str >> dw;
    CHECK(str == "over the archive");
    CHECK(dw == 0x12345678);
  }
  blocking.Close();
  peer2.Close();
  server.Close();

  // A datagram to the socket itself.
  CEventSocket udp;
  CHECK(udp.Create(0, SOCK_DGRAM, FD_READ | FD_WRITE, "127.0.0.1"));
  CHECK(udp.GetSockName(strAddr, nPort));
  CHECK(udp.SendTo("dgram", 5, nPort, "127.0.0.1") == 5);
  CHECK(PumpUntil(&udp.m_nReceive));
  memset(buf, 0, sizeof(buf));
  UINT nFromPort = 0;
  CHECK(udp.ReceiveFrom(buf, sizeof(buf), strAddr, nFromPort) == 5);
  CHECK(strcmp(buf, "dgram") == 0 && nFromPort == nPort);
  udp.Close();

  // WINSOCK.DLL has no IPv6.
  CAsyncSocket v6;
  CHECK(!v6.Socket(SOCK_STREAM, FD_READ, 0, AF_INET6));
  CHECK(::WSAGetLastError() == WSAEAFNOSUPPORT);

  if (g_failures == 0)
    printf("ALL PASSED\n");
}

/// Runs the tests from InitInstance and ends the program.
class CTestApp : public CWinApp {
public:
  /// Runs the tests; FALSE ends the program.
  virtual BOOL InitInstance() {
    RunTests();
    return FALSE;
  }
};

CTestApp theApp;
