1>NUL del .\user_data2.bin
1>NUL del .\user_data2_OTA.bin

..\..\..\prepend_header\prepend_header.exe -t userdata2 -p "raw_user_data2.bin" -m 1 -c sha256 -u 0xFFFD
1>NUL ren raw_user_data2_MP.bin user_data2_OTA.bin
..\..\..\md5\md5.exe "user_data2_OTA.bin"

1>NUL ren raw_user_data2.tmp user_data2.bin





