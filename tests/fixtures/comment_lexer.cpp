const char* ordinary = "not // a comment /* either */";
const char* escaped = "escaped quote: \" // still string";
const char* raw = R"tag(
  // raw line
  /* raw block */
)tag";
const char* prefixed = u8R"delim( // raw )delim";
auto block = 1; /* block with // marker */ auto after = 2; // real line
/* multi
 * line
 */ auto more = 3; /* another */ // final
// only line
const char* continued = "text \
// still inside string"; // trailing comment
// continued comment \
still comment
int after_comment;
auto grouped = 1'000; // decimal digit separator
auto hexadecimal = 0xA'FF; // hexadecimal digit separator
auto character = u'/'; // prefixed character literal
const char* raw_splice = R"x(before )x\
" // remains raw
after )x"; // after raw string
