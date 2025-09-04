#include "semantic.h"
#include "Intermediate_code_generation.h"
#include "object_code_generation.h"
#include <string.h>
#include <stdlib.h>

TreeNode *root;
int has_error = 0;
extern int yyparse(void);
extern void yyrestart(FILE *);

// 新增函数：检查文件内容是否包含struct关键字
int check_struct_keyword(FILE *f)
{
	// 获取文件大小
	fseek(f, 0, SEEK_END);
	long length = ftell(f);
	fseek(f, 0, SEEK_SET);

	// 分配内存缓冲区
	char *buffer = (char *)malloc(length + 1);
	if (!buffer)
	{
		perror("Memory allocation failed");
		return 1;
	}

	// 读取文件内容
	size_t read_len = fread(buffer, 1, length, f);
	buffer[read_len] = '\0';

	// 检查是否包含struct关键字
	int result = strstr(buffer, "struct") != NULL;

	free(buffer);
	return result;
}

int main(int argc, char** argv)
{
	if (argc <= 1)
	{
		return 1;
	}

	FILE *f = fopen(argv[1], "r");
	if (!f)
	{
		perror(argv[1]);
		return 1;
	}

	// 新增结构体关键字检查
	if (check_struct_keyword(f))
	{
		fprintf(stderr, "Cannot translate: struct is not supported\n");
		fclose(f);
		return 1;
	}

	// 重置文件指针到开头
	fseek(f, 0, SEEK_SET);
	yyrestart(f);

	yyparse();

	if (!has_error)
	{
		SemanticAnalyze(root);
		Intermediate_code_generation(root,argv[2]);
        // Intermediate_code_generation(root,argv[3]);
        generateObjectCode(argv[2]);
	}

	fclose(f);
	return 0;
}