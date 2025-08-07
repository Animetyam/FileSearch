#define _XOPEN_SOURCE 500

#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <dlfcn.h>
#include <dirent.h>
#include <sys/stat.h>
#include <limits.h>
#include <unistd.h>
#include <ftw.h>

#include "plugin_api.h"

int A = 0;
int N = 0;
int O = 0;
int P = 0;
int flag = 0;
char** plugs = NULL;
static int plug_count = 0;
int size = 10;
int opt = 0;
const char** opisanie = NULL;
void** plugs_dl = NULL;
int opts_to_pass_len = 0;
int longopts_len = 0;
char* cwd = NULL;
struct option *opts_to_pass = NULL;
struct option *longopts = NULL;

int walk_func_plug(const char *, const struct stat *, int, struct FTW *);
int walk_func_search(const char *, const struct stat *, int, struct FTW *);

int main(int argc, char *argv[]){	
	cwd = getcwd(cwd, 0);
	struct plugin_info pi = {0};
	plugs = (char**) malloc(size*sizeof(char*));
    
    if (!plugs) {
			fprintf(stderr, "ERROR: malloc() failed: %s\n", strerror(errno));
			goto END;
	}
		// проверяем, была ли введена опция -Р
	for (int i = 0; i < argc; i++) {
		if (!(strcmp(argv[i], "-P")) && (i != argc - 1)) {
			P = 1;
			int res = nftw(argv[i+1], walk_func_plug, 20, FTW_PHYS);
    		if (res < 0) {
    			perror("nftw");
    			return 1;
    		}
    	if (i+1==argc-1) flag=1;
			break;
		}
	}
	if (!P) {
		int res = nftw(cwd, walk_func_plug, 20, FTW_PHYS);
    	if (res < 0) {
    		perror("nftw");
    		return 1;
    	}
    }
    // идём по всем найденным плагинам
    for (int i = 0; i < plug_count; i++) {
    	void* dl = dlopen(plugs[i], RTLD_LAZY);
    	if (!dl) {
			fprintf(stderr, "ERROR: dlopen() failed: %s\n", dlerror());
		    goto END;
		}
		
		// Check for plugin_get_info() func
		void* func1 = dlsym(dl, "plugin_get_info");
		if (!func1) {
        	dlclose(dl);
            continue;
        }
        
        typedef int (*pgi_func_t)(struct plugin_info*);
        pgi_func_t pgi_func = (pgi_func_t)func1;            
    
        int ret = pgi_func(&pi);
		if (ret < 0) {
			fprintf(stderr, "ERROR: plugin_get_info() failed\n");
			goto END;
		}
		
		if (pi.sup_opts_len == 0) {
        	fprintf(stderr, "ERROR: library supports no options! How so?\n");
        	goto END;
    	}
					
		longopts_len = longopts_len + pi.sup_opts_len;
		longopts = (struct option*)realloc(longopts, longopts_len * sizeof(struct option));
		
		if (!longopts) {
			fprintf(stderr, "ERROR: realloc() failed: %s\n", strerror(errno));
			goto END;
		}
		
		plugs_dl = (void**)realloc(plugs_dl, longopts_len * sizeof(void*));
		
		if (!plugs_dl) {
		fprintf(stderr, "ERROR: realloc() failed: %s\n", strerror(errno));
			goto END;
		}
		// массив с описаниями опций
		opisanie = (const char**)realloc(opisanie, longopts_len * sizeof(const char*));
		
		if (!opisanie) {
		fprintf(stderr, "ERROR: realloc() failed: %s\n", strerror(errno));
			goto END;
		}
    	
		for (size_t j = 0; j < pi.sup_opts_len; j++) {
			memcpy(longopts + opt, &pi.sup_opts[j].opt, sizeof(struct option));
			opisanie[opt] = pi.sup_opts[j].opt_descr;
			plugs_dl[opt] = dl;
			opt++;
		}
	}
    if (argc == 1) {
        fprintf(stdout, "Usage: ./search [options] <start_dir>\n");
		fprintf(stdout, "Доступные опции:\n");
		fprintf(stdout, "-P dir\tКаталог с плагинами.\n");
		fprintf(stdout, "-A\tОбъединение опций плагинов с помощью операции «И» (действует по умолчанию).\n");
		fprintf(stdout, "-O\tОбъединение опций плагинов с помощью операции «ИЛИ».\n");
		fprintf(stdout, "-N\tИнвертирование условия поиска (после объединения опций плагинов с помощью -A или -O).\n");
		fprintf(stdout, "-v\tВывод версии программы и информации о программе (ФИО исполнителя, номер группы, номер варианта лабораторной).\n");
		fprintf(stdout, "-h\tВывод справки по опциям.\n\n");
		fprintf(stdout, "Доступные длинные опции: \n");
		if (longopts_len > 0) {
		    for (int i = 0; i < longopts_len; i++) {
		        fprintf(stdout, "\t--%s\t\t%s\n", longopts[i].name, opisanie[i]);
		    }
		}
		else {
		    fprintf(stdout, "none (!?)\n");
		}
		goto END;
	}
	
    opts_to_pass = calloc(longopts_len, sizeof(struct option));
    if (!opts_to_pass) {
        fprintf(stderr, "ERROR: calloc() failed: %s\n", strerror(errno));
        goto END;
    }
    while (1) {
        int opt_ind = 0;
        int ret;
        ret = getopt_long(argc, argv, "P::AONvh", longopts, &opt_ind);
        if (ret == -1) break;
        switch (ret) {
        	case 'A':
        		A = 1;
        		break;
        	case 'N':
        		N = 1;
        		break;
        	case 'O':
        		O = 1;
        		break;
        	case 'v':
        		fprintf(stdout, "Программа lab1yrpN3250. Версия: 1.1\n");
    			fprintf(stdout, "Автор программы: Юрков Руслан Павлович, группа N3250\n");
    			fprintf(stdout, "Вариант лабораторной работы №1: 22\n");
    			goto END;
    		case 'h':
    			fprintf(stdout, "Доступные опции:\n");
				fprintf(stdout, "-P dir\tКаталог с плагинами.\n");
				fprintf(stdout, "-A\tОбъединение опций плагинов с помощью операции «И» (действует по умолчанию).\n");
				fprintf(stdout, "-O\tОбъединение опций плагинов с помощью операции «ИЛИ».\n");
				fprintf(stdout, "-N\tИнвертирование условия поиска (после объединения опций плагинов с помощью -A или -O).\n");
				fprintf(stdout, "-v\tВывод версии программы и информации о программе (ФИО исполнителя, номер группы, номер варианта лабораторной).\n");
				fprintf(stdout, "-h\tВывод справки по опциям.\n\n");
				fprintf(stdout, "Доступные длинные опции: \n");
				if (longopts_len > 0) {
					for (int i = 0; i < longopts_len; i++) {
						fprintf(stdout, "\t--%s\t\t%s\n", longopts[i].name, opisanie[i]);
					}
				}
				else {
					fprintf(stdout, "none (!?)\n");
				}
				goto END;
			case 'P':
				if (flag) {
					fprintf(stdout, "Доступные опции:\n");
				fprintf(stdout, "-P dir\tКаталог с плагинами.\n");
				fprintf(stdout, "-A\tОбъединение опций плагинов с помощью операции «И» (действует по умолчанию).\n");
				fprintf(stdout, "-O\tОбъединение опций плагинов с помощью операции «ИЛИ».\n");
				fprintf(stdout, "-N\tИнвертирование условия поиска (после объединения опций плагинов с помощью -A или -O).\n");
				fprintf(stdout, "-v\tВывод версии программы и информации о программе (ФИО исполнителя, номер группы, номер варианта лабораторной).\n");
				fprintf(stdout, "-h\tВывод справки по опциям.\n\n");
				fprintf(stdout, "Доступные длинные опции: \n");
				if (longopts_len > 0) {
					for (int i = 0; i < longopts_len; i++) {
						fprintf(stdout, "\t--%s\t\t%s\n", longopts[i].name, opisanie[i]);
					}
				}
				else {
					fprintf(stdout, "none (!?)\n");
				}
				goto END;
				}
				break;
			case 0: {
#ifndef ALLOW_OPT_ABBREV
        
					int idx = 0;
					idx = (longopts + opt_ind)->has_arg ? 2 : 1;
					const char *actual_opt_name = argv[optind - idx] + 2;
					const char *found_opt_name = (longopts + opt_ind)->name;
					if (strcmp(actual_opt_name, found_opt_name)) {
						fprintf(stderr, "ERROR: unknown option: %s\n", argv[optind - idx]);
						goto END;
					}
#endif

				if (opts_to_pass_len == longopts_len) {
				    fprintf(stderr, "ERROR: too many options!\n");
				    goto END;
				}

				memcpy(opts_to_pass + opts_to_pass_len, longopts + opt_ind, sizeof(struct option));
				if ((longopts + opt_ind)->has_arg) {
				    (opts_to_pass + opts_to_pass_len)->flag = (int*)strdup(optarg);
				}
				opts_to_pass_len++;
				break;
			default:
				fprintf(stderr, "ERROR: unknown option");
			}
				break;
				        
        }
    }
    
    if (getenv("LAB1DEBUG")) {
        fprintf(stderr, "DEBUG: opts_to_pass_len = %d\n", opts_to_pass_len);
        for (int i = 0; i < opts_to_pass_len; i++) {
            fprintf(stderr, "DEBUG: passing option '%s' with arg '%s'\n",
                (opts_to_pass + i)->name,
                (char*)(opts_to_pass + i)->flag);
        }
    }
    errno = 0;
    char* search_dir = strdup(argv[argc-1]);
    int res2 = nftw(search_dir, walk_func_search, 10, FTW_PHYS); 
    if (res2 < 0) {
		perror("nftw");
		return 1;
    }
    free(search_dir);
    
    
	END:
    if (opts_to_pass) {
    	for (int i = 0; i < opts_to_pass_len; i++)
            free((opts_to_pass + i)->flag);
        free(opts_to_pass);
    }
    if (plugs) {
    	for (int j = 0; j < plug_count; j++) {
            free(plugs[j]);
    	}
    free(plugs);
    }
    if (longopts) free(longopts);
    if (opisanie) free(opisanie);
    if (plugs_dl) {
    	for (int i = 0; i < opt-1; i++) {
    		if (plugs_dl[i] != plugs_dl[i+1]) dlclose(plugs_dl[i]);
    	}
    	dlclose(plugs_dl[opt-1]);
    	for (int i = 0; i < opt; i++) {
    		plugs_dl[i] = NULL;
    	}
    }
    if (plugs_dl) free(plugs_dl);
    if (cwd) free(cwd);
    return 0;
}

int walk_func_plug(const char *fpath, const struct stat *sb, int typeflag, struct FTW *ftwbuf) {
	if (sb == NULL || ftwbuf == NULL) return 0;
	if (typeflag == FTW_F) {
        char* ext = strrchr(fpath, '.');
        if (ext != NULL && !strcmp(ext, ".so")) {
        	if (plug_count >= size) {
				size += 10;
				plugs = (char**)realloc(plugs, size*sizeof(char*));
		    }
				plugs[plug_count] = (char*)malloc((strlen(fpath)+1)*sizeof(char));
				strcpy(plugs[plug_count], fpath);
				plug_count++;
        }
    }
    return 0;	
}

int walk_func_search(const char *fpath, const struct stat *sb, int typeflag, struct FTW *ftwbuf) {
	if (sb == NULL || ftwbuf == NULL) return 0;
	if (typeflag == FTW_F) {
        	int ret_int = -1;
			int* result = calloc(opts_to_pass_len, sizeof(int));
			int* index = calloc(longopts_len, sizeof(int));
			size_t index_count = 0;
			for (int ii = 0; ii < opts_to_pass_len; ii++) {
				for (int jj = 0; jj < longopts_len; jj++) {
					if (!(strcmp(opts_to_pass[ii].name, longopts[jj].name))) {
						index[index_count] = jj;
						index_count++;
						break;
					}
				}
			}
			for (size_t ii = 0; ii < index_count - 1; ii++) {
				for (size_t jj = ii + 1; jj < index_count; jj++) {
					if (index[ii] > index[jj]) {
						int x = index[ii];
						index[ii] = index[jj];
						index[jj] = x;
					}
				}
			}
			size_t y = 0;
			int option = index[y];
			while (y < index_count) {
				ret_int++;
				int count = 0;
				for (size_t u = y + 1; u < index_count; u++) {
					if (plugs_dl[index[u]] == plugs_dl[option]) count++;
				}
				struct option* opts_tmp = NULL;
				opts_tmp = calloc(count + 1, sizeof(struct option));
				int c = 0;
				for (int k = 0; k < count + 1; k++) {
					for (int kk = 0; kk < longopts_len; kk++) {
						if (!(strcmp(opts_to_pass[kk].name, longopts[index[y+k]].name))) {
							opts_tmp[c] = opts_to_pass[kk];
							break;
						}
					}
					c++;
				}
					
					// Call plugin_process_file()
				void *func2 = dlsym(plugs_dl[option], "plugin_process_file");
        		if (!func2) {
            		fprintf(stderr, "WARNING: no plugin_process_file() function found\n");
            		free(result);
            		free(index);
            		free(opts_tmp);
            		return -1;
        		}
        		typedef int (*ppf_func_t)(const char*, struct option*, size_t);
    			ppf_func_t ppf_func = (ppf_func_t)func2;
    				
				result[ret_int] = ppf_func(fpath, opts_tmp, count + 1);
        		free(opts_tmp);
        		if ((y + count + 1) < index_count) {
							y += count + 1;
							option = index[y];
						}
						else break;
			}
			ret_int++;
			int count_1 = 0;
			for (int p = 0; p < ret_int; p++) {
				if (result[p] == 1) count_1++;
			}
			if (N) {
				if (A && !O) {
					if (count_1 != ret_int) fprintf(stdout, "%s\n", fpath);
				}
				else if (O && !A) {
					if (count_1 == 0) fprintf(stdout, "%s\n", fpath);
				}
				else if (!O && !A) {
					if (count_1 != ret_int) fprintf(stdout, "%s\n", fpath);
				}
			}
			else {
				if (A && !O) {
					if (count_1 == ret_int) fprintf(stdout, "%s\n", fpath);
				}
				else if (O && !A) {
					if (count_1 >= 1) fprintf(stdout, "%s\n", fpath);
				}
				else if (!O && !A) {
					if (count_1 == ret_int) fprintf(stdout, "%s\n", fpath);
				}
			}
			free(result);
			free(index);
    }
    return 0;
	
}
