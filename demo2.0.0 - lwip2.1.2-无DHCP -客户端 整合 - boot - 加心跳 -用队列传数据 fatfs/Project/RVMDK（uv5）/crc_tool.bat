::bin文件名
@set src_filename=APP

::需要命名成的文件名
@set dest_filename=update

::.bin文件所在目录
@set src_path=..\..\OBJ

::命名后的文件放置的目标路径
@set dest_path=..\..\OBJ\binary

@copy %src_path%\%src_filename%.bin %dest_path%\%dest_filename%.bin
@echo generated: %dest_filename%.bin

::文件末尾加入crc32校验
call add_crc32 %dest_path%\%dest_filename%.bin
@echo %dest_filename%.bin has been add crc32.
