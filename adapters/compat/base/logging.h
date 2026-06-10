// Shim for the Chromium include referenced by generate_stubs output.
// VLOG(n) << ... must compile and swallow its arguments.
#pragma once

namespace sinew_log_shim {
struct NullStream {
	template <typename T>
	NullStream &operator<<(const T &) {
		return *this;
	}
};
}  // namespace sinew_log_shim

#ifndef VLOG
#define VLOG(level) ::sinew_log_shim::NullStream()
#endif
