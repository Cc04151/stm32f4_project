#include "flash_port.h"

/**
  * @brief  scan_files 递归扫描FatFs内的文件
  * @param  path:初始扫描路径
  * @retval result:文件系统的返回值
  */
FRESULT scan_files (char* path) 
{ 
    FRESULT res;
    DIR dir;
    UINT i;
		FILINFO fno;
		int count =0;


    res = f_opendir(&dir, path);                   /* Open the directory */
    if (res == FR_OK) {
        for (;;) {
            res = f_readdir(&dir, &fno);           /* Read a directory item */
            if (fno.fname[0] == 0) break;          /* Break on error or end of dir */
            if (fno.fattrib & AM_DIR) {            /* The item is a directory */
                i = strlen(path);
                sprintf(&path[i], "/%s", fno.fname);
                res = scan_files(path);            /* Enter the directory */
                if (res != FR_OK) break;
                path[i] = 0;
            } else {                               /* The item is a file. */
                printf("%s/%s\n", path, fno.fname);
            }
						count++;
            if (count > 10) {  // 安全限制
                printf("Safety break after 10 entries\n");
                break;
						}
        }
        f_closedir(&dir);
    }

    return res;
}

