#pragma once
#include "records.hpp"

namespace spatial::delta {
inline constexpr size_t maxRecord = 6 * 1024 * 1024;

// One opaque, immutable record. An empty record denotes absence. The owner
// matches the key, generation and applied revision before requesting a delta.
// Pass an empty previous record for a self-contained refresh. At most 12 bytes
// larger than current. Skip unchanged revisions at the call site.
save::Bytes encode(records::View previous, records::View current);

// A relative patch also checks the baseline length and checksum. Replacements
// and erases are self-contained. Throws invalid_argument on malformed input,
// leaving the previous record intact. The owner validates semantic contents
// and publishes all related records together.
save::Bytes decode(records::View previous, records::View patch);
} // namespace spatial::delta
