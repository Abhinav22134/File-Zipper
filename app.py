import os
import glob
import re
import subprocess
import shutil
from flask import Flask, render_template, request, send_file

# Flask setup
app = Flask(__name__)
UPLOAD_FOLDER = './uploads'
DOWNLOAD_FOLDER = './downloads'
app.config['UPLOAD_FOLDER'] = UPLOAD_FOLDER
app.config['DOWNLOAD_FOLDER'] = DOWNLOAD_FOLDER

# Globals
filename = ""
ftype = ""


@app.route("/")
def home():
    # Clean old files
    for folder in [UPLOAD_FOLDER, DOWNLOAD_FOLDER]:
        filelist = glob.glob(os.path.join(folder, '*'))
        for f in filelist:
            os.remove(f)
    return render_template("home.html")


@app.route("/compress", methods=["GET", "POST"])
def compress():
    if request.method == "GET":
        return render_template("compress.html", check=0)

    up_file = request.files.get("file")
    if not up_file or len(up_file.filename) == 0:
        return render_template("compress.html", check=-1, error="No file selected.")

    global filename, ftype
    filename = up_file.filename
    upload_path = os.path.join(app.config['UPLOAD_FOLDER'], filename)
    up_file.save(upload_path)

    compressed_file = os.path.join(app.config['UPLOAD_FOLDER'], os.path.splitext(filename)[0] + "-compressed.bin")
    command = f'c.exe "{upload_path}"'

    try:
        process = subprocess.Popen(command, shell=True)
        process.wait(timeout=30)

        if os.path.exists(compressed_file):
            download_path = os.path.join(DOWNLOAD_FOLDER, os.path.basename(compressed_file))

            # Overwrite if exists
            if os.path.exists(download_path):
                os.remove(download_path)

            shutil.move(compressed_file, download_path)
            ftype = "-compressed.bin"
            print(f"✅ Compression complete: {download_path}")
            return render_template("compress.html", check=1)
        else:
            print("❌ Compression failed: file not found.")
            return render_template("compress.html", check=-1, error="Compression failed. File not found.")
    except subprocess.TimeoutExpired:
        process.kill()
        print("❌ Compression timed out.")
        return render_template("compress.html", check=-1, error="Compression timed out.")
    except Exception as e:
        print(f"❌ Compression error: {e}")
        return render_template("compress.html", check=-1, error=f"Compression error: {e}")


@app.route("/decompress", methods=["GET", "POST"])
def decompress():
    if request.method == "GET":
        return render_template("decompress.html", check=0)

    up_file = request.files.get("file")
    if not up_file or len(up_file.filename) == 0:
        return render_template("decompress.html", check=-1, error="No file selected.")

    global filename, ftype
    filename = up_file.filename

    # Save upload
    upload_path = os.path.join(app.config['UPLOAD_FOLDER'], filename)
    up_file.save(upload_path)

    # Sanitize and prepare output name
    clean_name = re.sub(r'[^A-Za-z0-9_.-]', '_', os.path.basename(filename))
    base_name = os.path.splitext(clean_name)[0]
    decompressed_file = os.path.join(app.config['UPLOAD_FOLDER'], base_name + "_decompressed")

    # Run d.exe
    command = f'd.exe "{upload_path}" "{decompressed_file}"'
    print(f"⚙️ Running decompression command: {command}")
    print(f"Expected output file: {decompressed_file}")

    try:
        process = subprocess.Popen(command, shell=True)
        process.wait(timeout=30)

        # Handle file extension variations
        possible_outputs = [
            decompressed_file,
            decompressed_file + ".txt",
            decompressed_file + "txt"
        ]

        # Find which one exists
        actual_output = next((f for f in possible_outputs if os.path.exists(f)), None)

        if actual_output:
            # Move safely to downloads folder
            download_path = os.path.join(DOWNLOAD_FOLDER, os.path.basename(actual_output))
            if os.path.exists(download_path):
                os.remove(download_path)

            shutil.move(actual_output, download_path)
            ftype = os.path.splitext(download_path)[1] or "_decompressed.txt"
            print(f"✅ Decompression complete: {download_path}")

            # Automatically trigger download after successful decompression
            return send_file(download_path, as_attachment=True)

        else:
            print("❌ Decompression failed: file not found.")
            return render_template("decompress.html", check=-1, error="Decompression failed. File not found.")

    except subprocess.TimeoutExpired:
        process.kill()
        print("❌ Decompression timed out.")
        return render_template("decompress.html", check=-1, error="Decompression timed out.")
    except Exception as e:
        print(f"❌ Decompression error: {e}")
        return render_template("decompress.html", check=-1, error=f"Decompression error: {e}")


@app.route("/download")
def download_file():
    global filename, ftype
    path = os.path.join(DOWNLOAD_FOLDER, os.path.splitext(filename)[0] + ftype)
    if os.path.exists(path):
        return send_file(path, as_attachment=True)
    else:
        return render_template("compress.html", check=-1, error="File not available for download.")


if __name__ == "__main__":
    app.run(debug=True)
