#ifndef Types
#define Types
#include <string>
#include <vector>

//类型占用的字节数：char 1、int 4、long 8，指针一律 8
//void 与 P_NONE 没有存储，返回 0
int type_size(int type);
int type_alignment(int type);
bool is_record(int type);

struct Member
{
	std::string name;
	int type;
	int count;
	int offset;
};

int declare_record(const std::string& tag, bool is_union);
bool record_is_defined(int type);
bool define_record(int type, std::vector<Member> members);
const Member* find_member(int type, const std::string& name);
int find_type_alias(const std::string& name);
bool declare_type_alias(const std::string& name, int type);
bool enum_tag_exists(const std::string& name);
bool declare_enum_tag(const std::string& name);
bool declare_enum_constant(const std::string& name, int value);
bool find_enum_constant(const std::string& name, int& value);
bool is_integer(int type);
bool is_scalar(int type);

//类型名，用于诊断；指针按层级在基类型后补 '*'
//返回静态缓冲区，一条诊断里只能取一次
const char* type_name(int type);

#endif // !Types
