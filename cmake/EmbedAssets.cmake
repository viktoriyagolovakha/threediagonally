set(generated_file "${OUTPUT_FILE}.tmp")
file(WRITE "${generated_file}" "#include \"EmbeddedAssets.h\"\n\nnamespace {\n")

set(entries "")
set(index 0)
foreach(asset IN LISTS ASSET_FILES)
    file(READ "${asset}" hex HEX)
    if(hex STREQUAL "")
        message(FATAL_ERROR "Empty game asset: ${asset}")
    endif()
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
    string(REGEX REPLACE "(........................................)" "\\1\n" bytes "${bytes}")
    file(APPEND "${generated_file}" "constexpr unsigned char asset${index}[] = {\n${bytes}\n};\n")
    string(APPEND entries "    {\"${asset}\", {asset${index}, sizeof(asset${index})}},\n")
    math(EXPR index "${index} + 1")
endforeach()

file(APPEND "${generated_file}" [=[
struct Entry {
    std::string_view name;
    EmbeddedAsset asset;
};
constexpr Entry assets[] = {
]=])
file(APPEND "${generated_file}" "\n${entries}")
file(APPEND "${generated_file}" [=[
};
}

EmbeddedAsset findEmbeddedAsset(std::string_view name) {
    for (const auto& entry : assets) {
        if (entry.name == name) return entry.asset;
    }
    return {};
}
]=])
file(RENAME "${generated_file}" "${OUTPUT_FILE}")
