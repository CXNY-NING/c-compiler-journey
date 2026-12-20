#include"token.h"
#include"types.h"
#include <algorithm>
#include <limits>
#include <map>
#include <set>
#include <utility>

struct Record
{
	std::string tag;
	bool is_union;
	bool defined;
	int size;
	int alignment;
	std::vector<Member> members;
};

static std::vector<Record> records;
static std::map<std::string, int> aliases;
static std::set<std::string> enum_tags;
static std::map<std::string, int> enum_constants;

bool is_record(int type)
{
	return type >= P_FIRST_RECORD && type - P_FIRST_RECORD < static_cast<int>(records.size());
}

int declare_record(const std::string& tag, bool is_union)
{
	if (!tag.empty())
	{
		if (enum_tag_exists(tag))
			return -1;
		for (std::size_t i = 0; i < records.size(); i++)
			if (records[i].tag == tag)
				return records[i].is_union == is_union ? P_FIRST_RECORD + static_cast<int>(i) : -1;
	}
	if (records.size() >= 256 - P_FIRST_RECORD)
		return -1;
	records.push_back({tag, is_union, false, 0, 1, {}});
	return P_FIRST_RECORD + static_cast<int>(records.size()) - 1;
}

bool record_is_defined(int type)
{
	return is_record(type) && records[type - P_FIRST_RECORD].defined;
}

bool define_record(int type, std::vector<Member> members)
{
	if (!is_record(type) || members.empty())
		return false;
	auto& record = records[type - P_FIRST_RECORD];
	if (record.defined)
		return false;
	long long size = 0;
	int alignment = 1;
	for (auto& member : members)
	{
		const int width = type_size(member.type);
		const int align = type_alignment(member.type);
		if (!width || !align)
			return false;
		const long long bytes = static_cast<long long>(width) * std::max(member.count, 1);
		const long long offset = record.is_union ? 0 : (size + align - 1) / align * align;
		size = std::max(size, offset + bytes);
		if (size > 16 * 1024 * 1024)
			return false;
		alignment = std::max(alignment, align);
		member.offset = static_cast<int>(offset);
	}
	record.size = static_cast<int>((size + alignment - 1) / alignment * alignment);
	record.alignment = alignment;
	record.defined = true;
	record.members = std::move(members);
	return true;
}

const Member* find_member(int type, const std::string& name)
{
	if (record_is_defined(type))
		for (const auto& member : records[type - P_FIRST_RECORD].members)
			if (member.name == name)
				return &member;
	return nullptr;
}

int find_type_alias(const std::string& name)
{
	const auto it = aliases.find(name);
	return it != aliases.end() ? it->second : -1;
}

bool declare_type_alias(const std::string& name, int type)
{
	return aliases.emplace(name, type).second;
}

bool enum_tag_exists(const std::string& name)
{
	return enum_tags.find(name) != enum_tags.end();
}

bool declare_enum_tag(const std::string& name)
{
	for (const auto& record : records)
		if (record.tag == name)
			return false;
	return enum_tags.emplace(name).second;
}

bool declare_enum_constant(const std::string& name, int value)
{
	return enum_constants.emplace(name, value).second;
}

bool find_enum_constant(const std::string& name, int& value)
{
	const auto it = enum_constants.find(name);
	if (it == enum_constants.end())
		return false;
	value = it->second;
	return true;
}

//类型占用的字节数；指针与 long 同为 8 字节
int type_size(int type)
{
	if (T_IS_PTR(type))
		return 8;
	if (is_record(type))
		return records[type - P_FIRST_RECORD].size;
	switch (T_BASE(type))
	{
	case P_CHAR:
		return 1;
	case P_INT:
		return 4;
	case P_LONG:
		return 8;
	}
	return 0;
}

int type_alignment(int type)
{
	return is_record(type) ? records[type - P_FIRST_RECORD].alignment : type_size(type);
}

bool is_integer(int type)
{
	return type == P_CHAR || type == P_INT || type == P_LONG;
}

bool is_scalar(int type)
{
	return is_integer(type) || T_IS_PTR(type);
}

//类型名；指针在基类型后面按层级补 '*'
//手写拷贝，不用 snprintf，避免各平台对它的支持差异
const char* type_name(int type)
{
	static char buf[64];
	const char* base;
	int n = 0;
	int i;

	std::string record_name;
	if (is_record(T_BASE(type)))
	{
		const auto& record = records[T_BASE(type) - P_FIRST_RECORD];
		record_name = std::string(record.is_union ? "union " : "struct ") + record.tag;
		base = record_name.c_str();
	}
	else switch (T_BASE(type))
	{
	case P_VOID: base = "void"; break;
	case P_CHAR: base = "char"; break;
	case P_INT:  base = "int"; break;
	case P_LONG: base = "long"; break;
	default:     base = "未知类型"; break;
	}

	while (base[n] != '\0' && n < 60)
	{
		buf[n] = base[n];
		n++;
	}
	for (i = 0; i < T_LEVEL(type) && n < 62; i++)
		buf[n++] = '*';
	buf[n] = '\0';
	return buf;
}
