// Copyright (c) 2010-2025 The YP-Spur Authors, except where otherwise indicated.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to
// deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
// sell copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include <setjmp.h>
#include <signal.h>
#include <stdio.h>

#ifdef __MINGW32__
#include <windows.h>
#endif  // __MINGW32__

#include <ypspur/param.h>
#include <ypspur/serial.h>
#include <ypspur/ssm_spur_handler.h>
#include <ypspur/yprintf.h>
#include <ypspur/ypspur-coordinator.h>

// --------------------------------------------------------------------------
// NOTE: libypspur-coordinator used to install a process-wide SIGINT handler
// (`emergency`) that called siglongjmp() into a jmp_buf set up on the
// coordinator thread's stack. That design is unsafe when the library is
// loaded into a process that has its own SIGINT strategy (e.g. a ROS 2 node
// with rclcpp's signal handling): SIGINT can be delivered to any thread,
// and a siglongjmp into a foreign thread's stack is rejected by glibc's
// __longjmp_chk, crashing the whole process with "stack smashing detected".
//
// The symbols below are kept for ABI compatibility with older callers such
// as the stand-alone ypspur-interpreter, but are no-ops. Shutdown is now
// cooperative: ypsc_kill() sets g_exit_by_api, and every worker thread
// checks this flag.
// --------------------------------------------------------------------------

#if defined(__MINGW32__)
BOOL WINAPI win32_ctrlc_handler(DWORD type)
{
  (void)type;
  ypsc_kill();
  return TRUE;
}
#endif  // defined(__MINGW32__)

void enable_ctrlc_handling(const int enable)
{
  (void)enable;
  // Intentionally no-op. libypspur-coordinator no longer installs a signal
  // handler of its own; the embedding application (or stand-alone
  // ypspur-coordinator main) is responsible for routing SIGINT to
  // ypsc_kill() if desired.
}

#if HAVE_SIGLONGJMP
sigjmp_buf* get_ctrlc_jmp_buf_ptr()
{
  // Returned buffer is unused by libypspur-coordinator now, but kept so
  // legacy callers still link.
  static sigjmp_buf unused;
  return &unused;
}
#elif HAVE_LONGJMP
jmp_buf* get_ctrlc_jmp_buf_ptr()
{
  static jmp_buf unused;
  return &unused;
}
#endif  // HAVE_SIGLONGJMP
