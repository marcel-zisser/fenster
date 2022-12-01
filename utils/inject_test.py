# Gitlab Runner Script from Benedikt Kantz
# https://discord.com/channels/692115878115934358/1016473044476239912/1016473046753738852

import os
from posixpath import join
import re
import glob
import time
import subprocess as sub
import os.path as path


def find_tests(test_dir="userspace/tests/", prefix="test"):
    test_files = [f for f in os.listdir(
        test_dir) if path.isfile(path.join(test_dir, f))]
    test_files = filter(lambda tf: re.search(re.compile(f"^{prefix}.*\.c"), tf), test_files)


    sweb_files = ['"/usr/'+test_file.replace(".c", ".sweb")+'"'
                  for test_file in test_files]
    return sweb_files

def inject_tests(tests=[]):
    if len(tests) == 0:
        tests = find_tests()

    user_progs = """

    # pragma once

    // DO NOT CHANGE THE NAME OR THE TYPE OF THE user_progs VARIABLE!
    char const *user_progs[] = {
        REPLACE_ME,
        0};

    """

    sweb_str = ",\n".join(tests)

    user_progs_injected = user_progs.replace("REPLACE_ME", sweb_str)

    with open("common/include/kernel/user_progs.h", "w") as f:
        f.write(user_progs_injected)
        print("injected!")


if __name__ == "__main__":
    inject_tests()
