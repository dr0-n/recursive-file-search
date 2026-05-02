#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>
#include <getopt.h>
#include <string.h>
#include <sys/param.h>
#include <unistd.h>
#include <limits.h>
#include <ctype.h>

short debug = 0;
char *search_goal = NULL;
size_t bufsize = 0;
void print_entry(const char *path) {
    if (!strcmp(path, ".") || !strcmp(path, ".."))
        return;

    printf("%s\n", path);

}

ssize_t has_goal_str(char *path){
	FILE* f = fopen(path, "r");
    if (!f) {
        if(debug){
        	fprintf(stderr, "ERROR: Failed to open file: %s\n", path);
        }
        return 0;
    }

    char *check_seq = NULL;
    check_seq = malloc(bufsize);

    if(check_seq == NULL){
    	if(debug){
    		fprintf(stderr, "ERROR: malloc can not allocate memory\n");
    	}
    	fclose(f);
    	return 0;
    }
    check_seq[bufsize - 1] = '\0';
    size_t offset = 0;
    int ch;    // !!
    ssize_t seek = 0;
    while ((ch = fgetc(f)) != EOF) {
    	check_seq[offset] = ch;
        offset++;
        seek++;
        if(offset % (bufsize - 1) == 0){

        	if(memcmp(search_goal, check_seq, bufsize) == 0){
        		fclose(f);
        		free(check_seq);
        		return seek - bufsize + 1;
        	}
        	offset--;
        	for(size_t i = 1; i < bufsize - 1; i++){
        		check_seq[i-1] = check_seq[i];
        	}
        }
    }
    free(check_seq);
    fclose(f);
    return -1;
}

void walk_dir(char *dir) {
    DIR *d = opendir(dir);
    if (d == NULL) {
    	if(debug) fprintf(stderr, "\u001b[31mFailed to opendir() %s\u001b[0m\n", dir);
        return;
    }

    while(1) {
        errno = 0;
        struct dirent *p = readdir(d);
        if (p == NULL) {
            if (errno != 0)
                continue;   // Проблема, переходим к следующему элементу
            else
                break;      // В каталоге больше ничего нет
        }
        if (strcmp(p->d_name, ".") && strcmp(p->d_name, "..")) {
		    char full_path[PATH_MAX] = {0};
		    sprintf(full_path, "%s/%s", dir, p->d_name);
		    if (p->d_type == DT_REG) {
		    	ssize_t seek = has_goal_str(full_path);
		        if(seek != -1){
		        	print_entry(full_path);
		        	if(debug){
        			fprintf(stderr, "\u001b[31mНайдена целевая последовательность байтов на позиции %ld\u001b[0m\n", seek);
        			}
		        }
		    }
		    if (p->d_type == DT_DIR) {
		        walk_dir(full_path);
		    }
        }
    }

    closedir(d);
}

int main(int argc, char* argv[]){

	if(getenv("DEBUG")){
		debug = 1;
		fprintf(stderr, "\u001b[31mDebug mode enabled\u001b[0m\n");
	}
	struct option long_options[] = {
		{"version", 0, NULL, 'v'},
		{"help", 0, NULL, 'h'}
	};
	char c;
	opterr = 0;  //для отключения стандартных сообщений от getopt
    while ((c = getopt_long(argc, argv, "vh", long_options, NULL)) != -1) {
        switch (c) {
            case 'v':
                printf("Версия 1.0\n");
                return 0;
            case 'h':
                printf("Help message\n");
                printf("Программа выполняет рекурсивный поиск файлов, в котором присутствует заданная строка шестнадцатиричного формата\nИспользование: %s [опции] каталог цель поиска\nЦель поиска имеет формат 0xhh[hh*]", argv[0]);
                return 0;
            default:
            	fprintf(stderr, "\u001b[31mНайдена неизвестная опция, попробуйте запустить программу снова\u001b[0m\n");
        		return -1;
        }
    }
     if (argc != 3) {
        fprintf(stderr, "\u001b[31mUsage: %s [опции] каталог  цель поиска\n цель поиска имеет формат 0xhh[hh*]\u001b[0m", argv[0]);
        return -1;
    }
    char *hex_str = argv[2];

    size_t hex_len = strlen(hex_str);
    if (hex_len < 3 || strncmp(hex_str, "0x", 2) != 0) {
        fprintf(stderr, "\u001b[31mОшибка: строка должна начинаться с '0x'\u001b[0m\n");
        return -1;
    }
    hex_len -= 2;

    if (hex_len % 2 != 0) {
        fprintf(stderr, "\u001b[31mОшибка: нечётное количество шестнадцатеричных цифр\u001b[0m\n");
        return -1;
    }
    bufsize = hex_len / 2;
    if (bufsize == 0) {
        fprintf(stderr, "\u001b[31mОшибка: пустая последовательность\u001b[0m\n");
        return -1;
    }

    // Проверка допустимости символов
    for (size_t i = 2; i < strlen(hex_str); i++) {
        if (!isxdigit(hex_str[i])) {
            fprintf(stderr, "\u001b[31mОшибка: недопустимый символ в шестнадцатеричной строке: '%c'\u001b[0m\n", hex_str[i]);
            return -1;
        }
    }
    bufsize ++;
    char* start_dir = argv[1];
    search_goal = malloc(bufsize);
    if (search_goal == NULL){
    	perror("\u001b[31mОшибка выделения памяти\u001b[0m");
    	return -1;
    }
	for (size_t i = 0; i < bufsize - 1; i++) {
    	sscanf(argv[2] + 2 + 2*i, "%2hhx", &search_goal[i]);
	}
	search_goal[bufsize - 1] = '\0';
	if(debug){
    	fprintf(stderr,"\u001b[31mЦель поиска в текстовом формате:'%s'; size = %ld\u001b[0m\n", search_goal, bufsize - 1);
    	fprintf(stderr,"\u001b[31mЦель поиска в формате hex: ");
    	for (size_t i = 0; i < bufsize - 1; i++) {
    		fprintf(stderr,"%2hhx", search_goal[i]);
		}
		fprintf(stderr,"\u001b[0m\n");
    }
    walk_dir(start_dir);
    free(search_goal);
	return 0;
}

