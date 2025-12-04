from datetime import datetime
import binascii
import subprocess
import os
import struct

app_filename = "Applcation.bin"
output_filename = "Applcation_pack.bin"

# get current time and format
current_time = datetime.now()
formatted_time = current_time.strftime("%Y/%m/%d %H:%M:%S")

# get current commit hash
result = subprocess.run(['git', 'rev-parse', 'HEAD'], stdout=subprocess.PIPE, text=True)
hash = result.stdout.strip()

# get firmware file size
app_len = os.path.getsize(app_filename)

# read firmware file content
with open(app_filename, "rb") as f:
    app_content = f.read()

# calculate crc32
crc32_value = 0x0D000721
crc32_value = binascii.crc32(app_content, crc32_value)

# save to new file
with open(output_filename, "wb") as f:
    # add compile time
    f.write(formatted_time.encode("ASCII"))
    f.write(struct.pack('<B', 0x00))
    
    # add git commit hash
    f.write(hash.encode("ASCII"))
    f.write(struct.pack('<I', app_len))
    
    # add firmware content
    f.write(app_content)
    
    # add crc32
    f.write(struct.pack('<I', crc32_value))

print(f"current hash: {hash}")
print(f"compile time: {formatted_time}")
print(f"file crc32  : {hex(crc32_value)}")
print(f"file size   : {app_len}")
