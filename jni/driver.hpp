#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <dirent.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <vector>
#include <sys/stat.h>
#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>

#ifndef PR_SET_PTRACER
#define PR_SET_PTRACER 0x59616d61
#endif

inline int getPID(char *PackageName);

class c_driver
{
private:
	int fd;
	pid_t pid;
	char m_driver_path[256];

	typedef struct _COPY_MEMORY
	{
		pid_t pid;
		uintptr_t addr;
		void *buffer;
		size_t size;
	} COPY_MEMORY, *PCOPY_MEMORY;

	typedef struct _MODULE_BASE
	{
		pid_t pid;
		char *name;
		uintptr_t base;
	} MODULE_BASE, *PMODULE_BASE;

	struct process
	{
		pid_t process_pid;
		char process_comm[15];
	};

	enum OPERATIONS
	{
		OP_INIT_KEY = 0x800,
		OP_READ_MEM = 0x801,
		OP_WRITE_MEM = 0x802,
		OP_MODULE_BASE = 0x803,
		OP_HIDE_PROCESS = 0x804,
	};

	char *driver_path()
	{

		const char *dev_path = "/dev";
		DIR *dir = opendir(dev_path);
		if (dir == NULL)
		{
			printf("\033[31m;1m [!] failed to open /dev \033[0m\n");
			return NULL;
		}

		const std::vector<std::string> excluded_names = {
			"binder", "common", "ashmem", "stdin", "stdout", "stderr"};

		struct dirent *entry;
		char *file_path = NULL;
		while ((entry = readdir(dir)) != NULL)
		{
			const char *current_name = entry->d_name;

			if (strcmp(current_name, ".") == 0 || strcmp(current_name, "..") == 0)
			{
				continue;
			}

			if (strstr(current_name, "gpiochip") != NULL ||
				strchr(current_name, '_') != NULL ||
				strchr(current_name, '-') != NULL ||
				strchr(current_name, ':') != NULL)
			{
				continue;
			}

			bool is_excluded = false;
			for (const auto &name : excluded_names)
			{
				if (strcmp(current_name, name.c_str()) == 0)
				{
					is_excluded = true;
					break;
				}
			}
			if (is_excluded)
			{
				continue;
			}

			size_t path_length = strlen(dev_path) + strlen(current_name) + 2;
			file_path = (char *)malloc(path_length);
			if (!file_path)
				continue;

			snprintf(file_path, path_length, "%s/%s", dev_path, current_name);

			struct stat file_info;
			if (stat(file_path, &file_info) < 0)
			{
				free(file_path);
				file_path = NULL;
				continue;
			}

			if (S_ISCHR(file_info.st_mode) || S_ISBLK(file_info.st_mode))
			{
				struct tm* tm_info = localtime(&file_info.st_ctime);
				if (!tm_info || tm_info->tm_year + 1900 <= 1980)
				{
					free(file_path);
					file_path = NULL;
					continue;
				}

				if (file_info.st_atime == file_info.st_ctime &&
					file_info.st_size == 0 &&
					file_info.st_gid == 0 &&
					file_info.st_uid == 0 &&
					strlen(current_name) == 6)
				{
					closedir(dir);
					return file_path;
				}
			}

			free(file_path);
			file_path = NULL;
		}

		closedir(dir);
		return NULL;
	}

public:
	c_driver()
	{
		fd = -1;
		pid = -1;
	}

	bool reinit()
	{
		char *device_name = driver_path();
		if (!device_name)
			return false;

		fd = open(device_name, O_RDWR);
		if (fd == -1)
		{
			free(device_name);
			return false;
		}

		strncpy(m_driver_path, device_name, sizeof(m_driver_path) - 1);
		m_driver_path[sizeof(m_driver_path) - 1] = '\0';
		free(device_name);
		return true;
	}

	void initialize(char *packageName)
	{
		this->pid = getPID(packageName);
	}

	bool isInitialized() {
		return this->pid > 0;
	}

	bool read(uintptr_t addr, void *buffer, size_t size)
	{
		COPY_MEMORY cm;

		cm.pid = this->pid;
		cm.addr = addr;
		cm.buffer = buffer;
		cm.size = size;

		if (ioctl(fd, OP_READ_MEM, &cm) != 0)
		{
			return false;
		}
		return true;
	}

	bool write(uintptr_t addr, void *buffer, size_t size)
	{
		COPY_MEMORY cm;

		cm.pid = this->pid;
		cm.addr = addr;
		cm.buffer = buffer;
		cm.size = size;

		if (ioctl(fd, OP_WRITE_MEM, &cm) != 0)
			return false;
		return true;
	}

	template <typename T>
	T read(uintptr_t addr)
	{
		T res;
		if (this->read(addr, &res, sizeof(T)))
			return res;
		return {};
	}

	template <typename T>
	bool write(uintptr_t addr, T value)
	{
		return this->write(addr, &value, sizeof(T));
	}

	uintptr_t get_module_base(char *name)
	{
		MODULE_BASE mb;
		char buf[0x100];
		strncpy(buf, name, sizeof(buf) - 1);
		buf[sizeof(buf) - 1] = '\0';
		mb.pid = this->pid;
		mb.name = buf;

		if (ioctl(fd, OP_MODULE_BASE, &mb) != 0)
		{
			return 0;
		}
		return mb.base;
	}

	void hide_process()
	{
		prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);
		prctl(PR_SET_NAME, "surfaceflinger", 0, 0, 0);
		prctl(PR_SET_PTRACER, 0, 0, 0, 0);
		ioctl(fd, OP_HIDE_PROCESS);
	}
};

/*--------------------------------------------------------------------------------------------------------*/

inline pid_t pid = -1;  // 进程ID

inline int getPID(char *PackageName)
{
	FILE *fp;
	char cmd[0x100] = {0};
	snprintf(cmd, sizeof(cmd), "pidof %s", PackageName);
	fp = popen(cmd, "r");
	if (fp) {
		fscanf(fp, "%d", &pid);
		pclose(fp);
	}
	return pid;
}
