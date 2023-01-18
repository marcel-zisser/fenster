# Gitlab Runner Script from Benedikt Kantz
# modified Mathias Ladstätter
# https://discord.com/channels/692115878115934358/1016473044476239912/1016473046753738852

import os
from posixpath import join
import re
import glob
import time
import subprocess as sub
import os.path as path
import inject_test
import argparse
# from discord import SyncWebhook
import requests
from datetime import datetime

URL = "https://discord.com/api/webhooks/1047889088923054130/K7b391YP7RDx4QWMlYcSZy4egCIgRginbOyr4c5BjMXvX-7xf6qkq_zM1x2V2J1uotL6"

now = datetime.now()

parser = argparse.ArgumentParser(description='Run Sweb tests')
all_tests = inject_test.find_tests()

parser.add_argument('--prefix', dest='prefix', default="test-",
                    help='Specify the prefix for testing...')

parser.add_argument('--timeout', dest='timeout', type=int, default=20,
                    help='Timeout used for one test')

args = parser.parse_args()
all_tests = inject_test.find_tests("userspace/tests/", args.prefix)
print("Will run: ")
for t in all_tests:
    print(f"Test: {t}")
def send_command(cmd: str):
    with open("/tmp/qemu.in", "w") as f:
        f.writelines([f"sendkey {c}\n" for c in cmd])
        time.sleep(0.1)
        f.write("sendkey kp_enter\n")


full_log = ""

def print_out(qemu_in):
    global full_log
    full_log = ""
    try:
        with open("/tmp/out.log", "r") as f:
            output_qemu = f.read()
            full_log = output_qemu
            print(f"[out]: {output_qemu}")

        output_qemu = qemu_in.read()
        full_log = full_log + output_qemu
        print(f"[sweb]: {output_qemu}")
    except Exception as e:
        pass
        #print("[qemu]: failed to communicate!")

passed = [""] * len(all_tests)
passed_job = True
index = 0

discord_str = "**FAILED TESTS** at " + now.strftime("%d.%m.%Y %H:%M:%S") + "\n"
for test in all_tests:

    print("[TEST]:", test)
    os.system("rm -rf /tmp/qemu.in /tmp/qemu.out /tmp/qemu /tmp/out.log")
    os.system("mkfifo -m a=rw /tmp/qemu.in")
    os.system("mkfifo -m a=rw /tmp/qemu.out")
    timeout = 50
    inject_test.inject_tests([test])
    code = os.system("cd build && make -j")
    print("make exited with", code)
    assert code == 0

    qemu = sub.Popen(
        "qemu-system-x86_64 -m 8M -drive file=SWEB.qcow2,index=0,media=disk -cpu qemu64 -debugcon file:/tmp/out.log -monitor pipe:/tmp/qemu -nographic -display none".split(" "), cwd="build", stdout=sub.PIPE, stderr=sub.PIPE)

    qemu_in = open("/tmp/qemu.out")
    time.sleep(2)
    send_command("")
    time.sleep(2)
    print("qemu started!")
    time.sleep(args.timeout)

    qemu.terminate()
    print_out(qemu_in)
    qemu_in.close()

    print(f"Ran {test}...")
    if("KERNEL PANIC" in full_log or "Assertion failed" in full_log or "dereferencing a null-pointer" in full_log or "exit_code: -1" in full_log):
        passed[index] = "{0} \t-> {1}\n".format("NOT passed", test.replace('"',"").replace("/usr/", ""),)
        discord_str += passed[index]
        for item in full_log.split("\n"):
            if "KERNEL PANIC" in item or "Assertion failed" in item or "dereferencing a null-pointer" in item or "exit_code: -1" in item:
                discord_str += item + "\n"
        discord_str +="\n\n"
        passed_job = False
    else:
        passed[index] = "{0} \t\t-> {1}\n".format("passed", test.replace('"',"").replace("/usr/", ""))
        
    index += 1
    print("Successfully!")

for i in passed:
    print(i)

if(not passed_job):
    # webhook.send(discord_str)
    data = {"content": discord_str + "\n\n"}
    response = requests.post(URL, json=data)
    exit(-1)
