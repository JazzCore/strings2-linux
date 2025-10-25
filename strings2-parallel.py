import os
import sys
import argparse
from multiprocessing.dummy import Pool
import multiprocessing
import subprocess
import pathlib


def spawn_process(cmdline):
    return_code = subprocess.call(cmdline, shell=True, stdout=subprocess.DEVNULL)
    print('Chunk finished: %s' % cmdline)
    return return_code

def get_block_device_size(filename):
    fd= os.open(filename, os.O_RDONLY)
    try:
        return os.lseek(fd, 0, os.SEEK_END)
    finally:
        os.close(fd)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(
                    prog='strings2-parallel',
                    description='Run strings2 on file or device in parallel mode. Results are written to separate file for each chunk.'
                    )
    parser.add_argument('FILE', help='path to input file')
    parser.add_argument("-b", "--block-size",
        help="Size of read block for each thread, in MB. Default - 1000 MB",
        nargs='?',
        type=int,
        default=1000,
        const=1000)
    parser.add_argument("-t", "--threads",
        help="number of threads. Default - number of cores",
        nargs='?',
        type=int,
        default=0,
        const=0)
    parser.add_argument("-d", "--directory",
        help="output directory. Default - current directory",
        nargs='?',
        type=str,
        default=".",
        const=".")

    args = parser.parse_args()

    in_path = os.path.abspath(args.FILE)
    if os.path.exists(in_path):
        is_block_device = False
        p = pathlib.Path(in_path)
        if p.is_block_device():
            is_block_device = True
            in_filename = os.path.splitext(os.path.basename(in_path))[0]
            in_size = get_block_device_size(in_path)
            block_size = args.block_size * 1000
            out_dir = os.path.abspath(args.directory)

            if not os.path.exists(out_dir):
                print("Output directory '%s' does not exist" % out_dir)
                sys.exit(-1)

            cmds = []
            for offset in range(0, round(in_size / block_size), 1000):
                cmd = "dd if='{in_path}' bs={block_size} skip={offset} count=1000 status=none | strings2 -s -o {0} > '{1}'".format(offset*block_size, os.path.join(out_dir, in_filename  + "-strings-%s.txt" % (offset*block_size)), in_path=in_path, block_size=block_size, offset=offset)
                cmds.append(cmd)
        else:
            in_filename = os.path.splitext(os.path.basename(in_path))[0]
            in_size = os.path.getsize(in_path)
            block_size = args.block_size * 1000
            out_dir = os.path.abspath(args.directory)

            if not os.path.exists(out_dir):
                print("Output directory '%s' does not exist" % out_dir)
                sys.exit(-1)

            cmds = []
            for offset in range(0, round(in_size / block_size), 1000):
                cmd = "dd if='{in_path}' bs={block_size} skip={offset} count=1000 status=none | strings2 -s -o {0} > '{1}'".format(offset*block_size, os.path.join(out_dir, in_filename  + "-strings-%s.txt" % (offset*block_size)), in_path=in_path, block_size=block_size, offset=offset)
                cmds.append(cmd)

        num_threads = args.threads if args.threads else multiprocessing.cpu_count()
        tp = Pool(num_threads)
        for cmd, returncode in enumerate(tp.imap(spawn_process, cmds)):
             if returncode != 0:
                 print("%d command failed: %d" % (cmd, returncode))
    else:
        print("Input file '%s' does not exist" % in_path)

