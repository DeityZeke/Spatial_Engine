# Freeze the author's MVX1 bytes in the shared owner. Keep the standard
# game reader and all its validation. No filesystem access on session start.
file(READ "${input}" bytes HEX)
string(REGEX REPLACE "(..)" "0x\\1," words "${bytes}")
file(WRITE "${output}" "#pragma once\nnamespace clearing::shared {\ninline constexpr unsigned char stoveBytes[]={\n${words}\n};\n}\n")
