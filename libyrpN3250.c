#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#include "plugin_api.h"

static char *g_lib_name = "libyrpN3250.so";

static char *g_plugin_purpose = "Check if the file has the given set of values";

static char *g_plugin_author = "Ruslan Yurkov";

#define OPT_DLSYMS_STR "dl-syms"

static struct plugin_option g_po_arr[] = {
    {
        {
            OPT_DLSYMS_STR,
            required_argument,
            0, 0,
        },
        "Required set of values"
    },
    
};

static int g_po_arr_len = sizeof(g_po_arr)/sizeof(g_po_arr[0]);

static int find_binary(char*, FILE*);

int plugin_get_info(struct plugin_info* ppi) {
    if (!ppi) {
        fprintf(stderr, "ERROR: invalid argument\n");
        return -1;
    }
    
    ppi->plugin_purpose = g_plugin_purpose;
    ppi->plugin_author = g_plugin_author;
    ppi->sup_opts_len = g_po_arr_len;
    ppi->sup_opts = g_po_arr;
    
    return 0;
}

int plugin_process_file(const char *fname,
        struct option in_opts[],
        size_t in_opts_len) {

    int ret = -1;
    
    unsigned char *ptr = NULL;
    
    char *DEBUG = getenv("LAB1DEBUG");
    
    if (!fname || !in_opts || !in_opts_len) {
        errno = EINVAL;
        return -1;
    }
    
    if (DEBUG) {
        for (size_t i = 0; i < in_opts_len; i++) {
            fprintf(stderr, "DEBUG: %s: Got option '%s' with arg '%s'\n",
                g_lib_name, in_opts[i].name, (char*)in_opts[i].flag);
        }
    };
    
    char *dlsyms = NULL;
    int got_dlsyms = 0;

#define OPT_CHECK(opt_var) \
    if (got_##opt_var) { \
        if (DEBUG) { \
            fprintf(stderr, "DEBUG: %s: Option '%s' was already supplied\n", \
                g_lib_name, in_opts[i].name); \
        } \
        errno = EINVAL; \
        return -1; \
    } \
    else { \
    	opt_var=malloc(strlen((char*)in_opts[i].flag)+1);\
        strcpy(opt_var,(char*)in_opts[i].flag);\
        got_##opt_var = 1; \
    }
    
    for (size_t i = 0; i < in_opts_len; i++) {
        if (!strcmp(in_opts[i].name, OPT_DLSYMS_STR)) {
            OPT_CHECK(dlsyms)
        }
        else {
            errno = EINVAL;
            return -1;
        }
    }
    
    if (!got_dlsyms) {
        if (DEBUG) {
            fprintf(stderr, "DEBUG: %s: Set of values was not supplied.\n",
                g_lib_name);
        }
        errno = EINVAL;
        return -1;
    }
    
    if (DEBUG) {
        fprintf(stderr, "DEBUG: %s: Inputs: dl-syms = %s", g_lib_name, dlsyms);
    }
    
    int saved_errno = 0;
    
    int fd = open(fname, O_RDONLY);
    if (fd < 0) {
        // errno is set by open()
        return -1;
    }
    
    struct stat st = {0};
    int res = fstat(fd, &st);
    if (res < 0) {
        saved_errno = errno;
        close(fd);
        goto END;
    }
    
    // Check that size of file is > 0
    if (st.st_size == 0) {
        if (DEBUG) {
            fprintf(stderr, "DEBUG: %s: File size should be > 0\n",
                g_lib_name);
        }
        saved_errno = ERANGE;
        close(fd);
        goto END;
    }
    int dlina=st.st_size;
    
    ptr = mmap(0, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (ptr == MAP_FAILED) {
        saved_errno = errno;
        close (fd);
        goto END;
        
    }
    close(fd);
    if (DEBUG) {
        fprintf(stderr, "DEBUG: %s: Calculated value = %s\n", 
            g_lib_name, dlsyms);
    }
    
    FILE *f=fopen(fname, "r");
    
    char* kl=strrchr(fname, '.');
    if (kl != NULL) {
    	if (!strcmp(kl, ".so")) ret=find_binary(dlsyms, f);
    	else ret = 0;
    }

    fclose(f);
    END:
    if (ptr != MAP_FAILED && ptr != NULL) munmap(ptr, dlina);
	free(dlsyms);
    // Restore errno value
    errno = saved_errno;
    return ret;    

}

int find_binary(char mas[], FILE *p) {
	int len=0;
	char* ptr = NULL;
	char symbol1 = ','; 
	char symbol2='/'; 
	while (1) { 
		ptr = strchr(mas, symbol1);
		if (ptr != NULL){
			*ptr=symbol2;
			len++; 
		}
		else break;
	}
	len++;
	char **pc = NULL;
	pc=(char**)malloc(len*sizeof(char*));
	char sep[] = "/";
	ptr = strtok(mas, sep);
	int i=0;
	while (ptr != NULL)
	{
		pc[i]=(char*)malloc(strlen(ptr)*sizeof(char)+1);
		strcpy(pc[i], ptr);
		ptr = strtok(NULL, sep);
		i++;
	}
	int result = 0;
	for (int jj = 0; jj < len; jj++) {
		char ch = '0';
		int m = 0;
		size_t count = 0;
		while (1) {
			size_t n = fread(&ch, sizeof(char), 1, p);
			if (ch == (pc[jj])[m]) {
				count++;
				m++;
				if (count == strlen(pc[jj])) {
					result++;
					break;
				}
			}
			else {
				m = 0;
				count = 0;
			}
			if (feof(p) && n == 0) break;
		}
	}
	i = len - 1;
	while(i!=-1)
	{
		free(pc[i]);
		i--;
	}
	free(pc);
	if (result == len) return 1;
	else return 0;
}

