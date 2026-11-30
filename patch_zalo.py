import os
import json
import struct
import hashlib

zalo_dir = r"C:\Users\xd\AppData\Local\Programs\Zalo\Zalo-26.11.20"
asar_path = os.path.join(zalo_dir, r"resources\app.asar")
asar_bak = os.path.join(zalo_dir, r"resources\app.asar.bak")
exe_path = os.path.join(zalo_dir, "Zalo.exe")
exe_bak = os.path.join(zalo_dir, "Zalo.exe.bak")

with open(asar_bak, "rb") as f:
    asar_data = bytearray(f.read())

# Read header
header_bytes = asar_data[:16]
header_size = struct.unpack('<I', header_bytes[12:16])[0]

# 4-byte aligned base offset for file data
pad = (4 - (header_size % 4)) % 4
base_offset = 16 + header_size + pad

header_raw = asar_data[16:16 + header_size].decode('utf-8')
hdr_json = json.loads(header_raw)

dbg_info = hdr_json['files']['debug-guard.js']
dbg_offset = base_offset + int(dbg_info['offset'])
dbg_size = dbg_info['size']

dbg_content = asar_data[dbg_offset:dbg_offset + dbg_size]

# Verify original hash
old_file_hash = dbg_info['integrity']['hash']
assert hashlib.sha256(dbg_content).hexdigest() == old_file_hash, "Original hash mismatch!"

target = b"\tif (!app.isPackaged) return false;"
replacement = b"\treturn false;                     "

assert len(target) == len(replacement)
assert target in dbg_content, "target not found in debug-guard.js"

idx = dbg_content.find(target)
dbg_content[idx:idx + len(target)] = replacement
asar_data[dbg_offset:dbg_offset + dbg_size] = dbg_content

# Calculate new file hash
new_file_hash = hashlib.sha256(dbg_content).hexdigest()
print(f"Old file hash: {old_file_hash}")
print(f"New file hash: {new_file_hash}")

# Update header
assert len(old_file_hash) == len(new_file_hash)
new_header_raw = header_raw.replace(old_file_hash, new_file_hash)
assert len(new_header_raw) == len(header_raw), "Header length changed!"

asar_data[16:16 + header_size] = new_header_raw.encode('utf-8')

# Calculate new header hash
new_header_bytes = asar_data[16:16 + header_size]
new_hdr_sha = hashlib.sha256(new_header_bytes).hexdigest().encode('ascii')

with open(exe_bak, "rb") as f:
    exe_data = bytearray(f.read())

old_hdr_sha = b"da8db36bbdc9a12cb94ca02f14a353c2abfbb9835184195a7c0c74b5c2fcdcf1"
print(f"Old header sha: {old_hdr_sha.decode('ascii')}")
print(f"New header sha: {new_hdr_sha.decode('ascii')}")

assert old_hdr_sha in exe_data, "Old header sha not found in Zalo.exe"
exe_idx = exe_data.find(old_hdr_sha)
exe_data[exe_idx:exe_idx + len(old_hdr_sha)] = new_hdr_sha

# Write back asar
with open(asar_path, "wb") as f:
    f.write(asar_data)
print("app.asar updated successfully.")

# Write back exe
with open(exe_path, "wb") as f:
    f.write(exe_data)
print("Zalo.exe updated successfully.")
