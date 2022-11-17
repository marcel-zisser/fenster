#include "FileSystemInfo.h"
#include "Dentry.h"
#include "kstring.h"
#include "assert.h"
#include "Inode.h"
#include "Path.h"

FileSystemInfo::FileSystemInfo() :
    root_(), pwd_()
{
}

FileSystemInfo::FileSystemInfo(const FileSystemInfo& fsi) :
    root_(fsi.root_), pwd_(fsi.pwd_)
{
//  Path usr_root;
//  fsi.root_.child("usr", usr_root_);
}

FileSystemInfo::~FileSystemInfo()
{
}
