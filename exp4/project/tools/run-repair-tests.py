import subprocess,sys,tempfile
with tempfile.TemporaryDirectory(prefix="campus-repair-") as folder:
    subprocess.run([sys.argv[1],folder],check=True)
