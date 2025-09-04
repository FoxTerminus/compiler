#include "semantic.h"

TreeNode* root;
int has_error = 0;
extern int yyparse(void);
extern void yyrestart(FILE*);

int main(int argc, char** argv) {
	// 检查命令行参数数量，如果小于等于1个参数，说明没有提供文件名，程序退出
	if (argc <= 1) {
		return 1;
	}

	// 尝试以只读模式打开命令行参数指定文件
	FILE* f = fopen(argv[1], "r");
	if (!f) {
		// 打开文件失败
		perror(argv[1]);
		return 1;
	}

	// 调用yyrestart函数，将输入流设置为打开的文件
	yyrestart(f);

	// 调用yyparse函数进行解析
	yyparse();

	// 无报错则正常输出
	if (!has_error) {
        // traverse(root, 0);
        SemanticAnalyze(root);
    }

	// 关闭文件
	fclose(f);

	return 0;
}
