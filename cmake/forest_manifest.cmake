# This digest identifies the output of the current compiler and exact generator.
# Only the trusted build supplies it. Never take an expected hash from the pack.
file(SHA256 "${pack}" digest)
file(SIZE "${pack}" size)
file(WRITE "${header}" "constexpr char forestDigest[] = \"${digest}\";\nconstexpr size_t forestBytes = ${size};\n")
