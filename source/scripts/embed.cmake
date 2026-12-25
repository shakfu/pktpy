# Write the text file INPUT to OUTPUT as a C array: const unsigned char NAME[].
# Bytes, because MSVC limits the length of a string literal.
file(READ ${INPUT} hex HEX)
string(REGEX REPLACE "(..)" "0x\\1," bytes "${hex}")
file(WRITE ${OUTPUT} "static const unsigned char ${NAME}[] = {${bytes}0};\n")
