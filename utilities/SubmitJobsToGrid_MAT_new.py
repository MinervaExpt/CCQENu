import os, sys, time, datetime
from optparse import OptionParser
import subprocess
import shutil
import datetime

import platform

###########################################################
#  Script: JobSubmission python script for submitting
#          analysis jobs to the grid
###########################################################

# HMS - modify to use dropbox and do cleaner tar
# June 2022


# make a time stamp in local time for jobs
def timeform():
    now = datetime.datetime.now()
    timeFormat = "%Y%m%d%H%M%S"
    nowtime = now.strftime(timeFormat)
    return nowtime


# # write a line to the wrapper, make certain it is properly terminated
# def writewrap(mywrapper, text):
#     mywrapper.write("echo '#cmd: \t%s'\n" % (text.replace("\n", "")))
#     mywrapper.write("%s\n" % (text))


def writeOptions(parser):
    print("Now write options to the parser")
    # Directory to write output
    _user_ = os.getenv("USER")
    parser.add_option(
        "--outdir",
        dest="outdir",
        help="Directory to write tagged output directory to",
        default="/pnfs/minerva/scratch/users/" + _user_ + "/default_analysis_loc/",
    )
    parser.add_option(
        "--tardir",
        dest="tardir",
        help="Tarball location",
        default="/pnfs/minerva/scratch/users/" + _user_ + "/tars/",
    )
    parser.add_option(
        "--basedir",
        dest="basedirpath",
        help="Base directory for making tarball (full path)",
        default="NONE",
    )
    parser.add_option(
        "--rundir",
        dest="rundir",
        help="relative path in basedir for the directory you run from, if different",
        default=".",
    )
    parser.add_option(
        "--setup", dest="setup", help="relative path in basedir to the setup script", default="."
    )
    parser.add_option(
        "--config",
        dest="config",
        help="relative path in rundir for json config file (CCQEMAT)",
        default="./test_v9",
    )
    parser.add_option(
        "--stage",
        dest="stage",
        help="Processing type [CCQEMAT or (future) EventLoop]",
        default="NONE",
    )
    parser.add_option(
        "--sample",
        dest="sample",
        help="[OPTIONAL] Sample type to set $MYSAMPLE when doing 1 sample/job otherwise you can still use a hardcoded list of samples ",
        default="QElike",
    )
    parser.add_option(
        "--playlist",
        dest="playlist",
        help="Playlist type",
        default="minervame5A",
        choices=[
            "minervame5A",
            "minervame6A",
            "minervame6B",
            "minervame6C",
            "minervame6D",
            "minervame6E",
            "minervame6F",
            "minervame6G",
            "minervame6H",
            "minervame6I",
            "minervame6J",
            "fullsample",
        ],
    )
    parser.add_option(
        "--cleanup",
        dest="docleanup",
        help="[OPTIONAL] If you want to rerun jobs that failed at submission or failed to write out a root file",
        default="NONE",
        choices=["submitscripts", "outdirs", "outroot", "NONE"],
    )
    parser.add_option(
        "--model",
        dest="model",
        help="[OPTIONAL] Model tune type to set $MYMODEL for MinervaModel. Defaults to MnvTunev1 ",
        default="MnvTunev1",
    )
    parser.add_option(
        "--warp", dest="warp", help="[OPTIONAL] Set a warp to $MYWARP for a warp. Defaults to none"
    )

    parser.add_option(
        "--prescale", dest="prescale", help="Prescale MC by this factor (CCQEMAT)", default="1"
    )
    ##########################################################################
    #  Options for making tar files....Basically you can make tarfiles
    #######################################################################
    parser.add_option("--tag", dest="tag", help="Tag your release", default="tag_")
    parser.add_option(
        "--mail",
        dest="mail",
        help="Want mail after job completion or failure",
        default=False,
        action="store_true",
    )
    parser.add_option(
        "--sametar",
        dest="sametar",
        help="Recycle the same tar file for jobsubmission",
        default=False,
        action="store_true",
    )
    parser.add_option(
        "--tarfilename",
        dest="tarfilename",
        help="Name of the tarfile you want to use",
        default="NA",
    )
    parser.add_option(
        "--oldtarfile",
        dest="oldtarfile",
        help="Name of the old tarfile you want to use",
        default="NA",
    )
    parser.add_option("--memory", dest="memory", help="memory request in MB", default="2000")
    parser.add_option(
        "--notimestamp",
        dest="notimestamp",
        help="Flag to TURN OFF time stamp in the tag",
        default=False,
        action="store_true",
    )
    parser.add_option(
        "--debug",
        dest="debug",
        help="debug script locally so no ifdh",
        default=False,
        action="store_true",
    )
    parser.add_option(
        "--tmpdir",
        dest="tmpdir",
        help="temporary local directory to store tarfile during this script",
        default=".",
    )
    parser.add_option(
        "--exe",
        dest="theexe",
        help="relative path for the executable (CCQEMAT)",
        default="$CCQEMAT/sidebands_v2",
    )
    parser.add_option(
        "--expected-lifetime",
        dest="lifetime",
        help="job lifetime in format like 12h, 1d, 60m",
        default="12h",
    )


"""
Needs to:
    1. make a wrapper
    2. write the tar procedure to the wrapper
    3. write the setup to the wrapper
    4. write the ccqemat to the wrapper
    5. chmod the wrapper
    6. make command string including wrapper
    7. run the command
    8. write to files
    8. clean up

"""


class JobSubmitter:
    fullsample = [
        "minervame5A",
        "minervame6A",
        "minervame6B",
        "minervame6C",
        "minervame6D",
        "minervame6E",
        "minervame6F",
        "minervame6G",
        "minervame6H",
        "minervame6I",
        "minervame6J",
    ]

    def __contains__(self, attribute_name):
        # Helper to check if something is stored in this
        return hasattr(self, attribute_name)

    def __init__(self, opts):
        tag_name = str(opts.tag)
        print("running over sample %s and playlist %s" % (opts.sample, opts.playlist))
        if tag_name == "tag_":
            print("YOU DIDNT SPECIFY ANY ANY TAG...SO I WILL USE MY OWN TAGGING SCHEME")
            # You can add in your own tagging scheme
            tag_name += "default_"
        self.tag_name = tag_name
        self.tarfilenames_list = []
        # print("Is everything fine till here*********")
        # Add the time stamp to tag

        # First check the playlists you want
        playlist_list = self.GetPlaylistLists(opts)

        # Now set up all the dirs you need
        self.SetupBaseDirs(opts)

        # Now build a wrapper?
        print("Tag for this version is ", tag_name)

        # Now build a command for each playlist
        commands = []
        wrapper_names = []
        for i in range(len(self.playlist_list)):
            playlist = self.playlist_list[i]
            print(
                "================================================================================"
            )
            print("starting on writing wrappers and tarring for playlist %s" % playlist)
            tmp_tag_name = self.tag_name
            if not opts.notimestamp:
                tmp_tag_name += "_"
                tmp_tag_name += timeform()
            self.tmp_tag_name = tmp_tag_name

            tmp_suboutdir = self.SetupSubDirs(opts, tag_name=tmp_tag_name, playlist=playlist)
            # First you need to make a wrapper
            tmp_wrapper_name = "%s_%s_%s_%s_%s_wrapper_%s.sh" % (
                opts.stage,
                playlist,
                opts.model,
                opts.warp,
                opts.sample,
                tmp_tag_name,
            )
            mywrapper = open(tmp_wrapper_name, "w")
            mywrapper.write("#!/bin/sh\n")  # don't wrap this one
            # Add everyting to the wrapper
            print(
                "--------------------------------------------------------------------------------"
            )
            self.writeTarInfo(wrapper=mywrapper, opts=opts)
            print(
                "--------------------------------------------------------------------------------"
            )
            self.writeSetups(wrapper=mywrapper, opts=opts)
            print(
                "--------------------------------------------------------------------------------"
            )
            self.writeMacro(
                wrapper=mywrapper,
                playlist=playlist,
                tag=tmp_tag_name,
                suboutdir=tmp_suboutdir,
                opts=opts,
            )
            print(
                "--------------------------------------------------------------------------------"
            )
            mywrapper.close()
            subprocess.run(["chmod", "777", tmp_wrapper_name])
            # Now build the jobsub command
            jobsubcmd = self.writeJobsubCommand(
                # tardir=opts.tardir,
                # tarname=opts.tarfilename,
                wrapper_name=tmp_wrapper_name,
                opts=opts,
            )
            commands.append(jobsubcmd)
            wrapper_names.append(tmp_wrapper_name)
        print("================================================================================")
        self.commands = commands
        self.wrapper_names = wrapper_names

    def writeTarInfo(self, wrapper, opts):
        print("working on tar")
        # First make the tarname
        tmp_tarfile_name = "myareatar_%s.tar.gz" % (self.tmp_tag_name)
        # If you're using an input tar, check if it exists
        self.tardir = opts.tardir
        if opts.sametar == True:
            if opts.oldtarfile != "NA":
                if os.path.exists((opts.tardir, opts.oldtarfile)):
                    # If it does, copy it and and change its name to the current one
                    shutil.copy(
                        os.path.join(opts.tardir, opts.oldtarfile),
                        os.path.join(opts.tardir, tmp_tarfile_name),
                    )
                    self.tarfile_ismade = True
            if "tarfile_name" in self:
                tmp_tarfile_name = self.tarfile_name
        self.tarfile_name = tmp_tarfile_name
        if not opts.debug:
            # First check if the tar is made
            tmp_tarfile_ismade = False
            if "tarfile_ismade" in self:
                tmp_tarfile_ismade = self.tarfile_ismade
            elif os.path.exists(os.path.join(opts.tardir, self.tarfile_name)):
                tmp_tarfile_ismade = True

            # If you want to use the same tar and you already have a tar, do this
            if opts.sametar == True and tmp_tarfile_ismade:
                print(" I am using the old tar file %s" % self.tarfile_name)
            else:
                # some tar voodoo to get a tarball that has the name of the directory the code is in but not the rest of the path.  Go into the directory above, tar up just that name.
                here = os.getenv("PWD")

                os.chdir(self.basedirbasepath)
                print(" move to directory", self.basedirbasepath, os.getcwd())
                if not os.path.exists(opts.tmpdir):
                    print("--tmpdir=", opts.tmpdir, " seems not to exist, making it")
                    os.makedirs(opts.tmpdir)
                tarname = self.createTarball(opts.tmpdir)
                # and then go back to where we were.
                os.chdir(here)
                print(" moved back to to directory:", here, os.getcwd())

            # This will unpack the tarball we just made above
            # self.writeTarballProceedure(wrapper, self.basedirbasename)
            print("I will be making the tarball upacking with this version")
            print("Path is", self.basedirbasename)
            self.writewrap(wrapper, "cd $INPUT_TAR_DIR_LOCAL\n")
            self.writewrap(wrapper, "ls\n")
        print("done with tar")

    def writeSetups(self, wrapper, opts):
        """
        This writes the setup command to the wrapper
        """
        print("writing the setups to the wrapper")
        self.writewrap(wrapper, "cd $INPUT_TAR_DIR_LOCAL\n")
        self.writewrap(wrapper, 'echo "in code directory"\n')
        self.writewrap(wrapper, "pwd\n")
        self.writewrap(wrapper, "ls -lt \n")
        topdir = "$INPUT_TAR_DIR_LOCAL/" + self.basedirbasename
        self.writewrap(wrapper, "cd " + topdir + "\n")
        self.writewrap(wrapper, "export BASEDIR=$PWD\n")
        self.writewrap(wrapper, "export RUNDIR=$BASEDIR/" + opts.rundir + "\n")
        self.writewrap(wrapper, "export GFAL_PLUGIN_DIR=/usr/lib64/gfal2-plugins\n")
        self.writewrap(wrapper, "export GFAL_CONFIG_DIR=/etc/gfal2.d\n")
        self.writewrap(wrapper, "ls\n")
        self.writewrap(wrapper, 'echo "set codelocation $BASEDIR";pwd\n')
        self.writewrap(wrapper, "ls -lt \n")
        # on the remote node the path is shorter.
        setuppath = os.path.join("$INPUT_TAR_DIR_LOCAL", self.basedirbasename, opts.setup)
        if not os.path.exists(os.path.join(opts.basedirpath, opts.setup)):
            print("setup path ", setuppath, " does not exist")
            sys.exit(1)
        self.writewrap(wrapper, 'echo "setup"; cat ' + setuppath + "\n")
        self.writewrap(wrapper, "source " + setuppath + " \n")
        # writewrap(mywrapper,"setup ifdhc\n")
        self.writewrap(wrapper, 'echo "after setup";pwd\n')
        return

    def writeMacro(self, wrapper, tag, playlist, suboutdir, opts):
        """
        This writes the macro (eg sidebands_v2) command to the wrapper
        """
        print("writing the macro to the wrapper")
        self.writewrap(wrapper, 'echo "go to scratch dir and run it"\n')
        self.writewrap(wrapper, "cd $_CONDOR_SCRATCH_DIR\n")
        # tell it where to find the code to run
        self.writewrap(wrapper, "export CCQEMAT=$RUNDIR\n")
        self.writewrap(wrapper, 'echo "check on weights" $MPARAMFILESROOT\n')
        self.writewrap(wrapper, 'echo " check on CCQEMAT" $CCQEMAT')
        self.writewrap(wrapper, "export MYPLAYLIST=" + playlist + "\n")
        self.writewrap(wrapper, "export MYSAMPLE=" + opts.sample + "\n")
        self.writewrap(wrapper, "export MYMODEL=" + opts.model + "\n")
        self.writewrap(wrapper, "export MYWARP=" + opts.warp + "\n")
        theexe = opts.theexe
        mylog = "%s_%s_%s.log" % (
            os.path.basename(opts.theexe),
            os.path.basename(opts.config),
            tag,
        )
        self.writewrap(
            wrapper,
            os.path.join("time $RUNDIR", opts.theexe)
            + " "
            + os.path.join("$RUNDIR", opts.config)
            + " "
            + opts.prescale
            + " >& %s \n" % (mylog),
        )
        self.writewrap(wrapper, "cat " + mylog + "\n")
        self.writewrap(wrapper, 'echo "run returned " $?\n')
        self.writewrap(wrapper, "ls -lrt\n")
        if not opts.debug:
            self.writewrap(wrapper, "ifdh cp -D *.root " + suboutdir + "/\n")
            self.writewrap(wrapper, 'echo "ifdh returned " $?\n')
            self.writewrap(wrapper, "ifdh cp -D %s %s/\n" % (mylog, suboutdir))
            self.writewrap(wrapper, 'echo "ifdh returned " $?\n')

        return

    def writeJobsubCommand(self, wrapper_name, opts):
        """
        This writes up the command for jobsub
        """
        # print("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~")
        print("writing the jobsub command")
        cmd = []
        # cmd = ""
        # Group of experiment
        cmd.append("jobsub_submit")
        cmd.append("--group")
        cmd.append("minerva")
        # cmd.append("--group=minerva")
        cmd.append("--resource-provides=usage_model=DEDICATED,OPPORTUNISTIC")
        # make a very complicated thing to tell it to use a singularity image
        ostype = platform.platform()
        if "el7" in ostype:
            cmd.append("--singularity-image")
            cmd.append("/cvmfs/singularity.opensciencegrid.org/fermilab/fnal-wn-el9:latest")
            # cmd.append(
            #     "--singularity-image=/cvmfs/singularity.opensciencegrid.org/fermilab/fnal-wn-el9:latest"
            # )
        cmd.append("--auth-methods=token")
        # added 2025-05 to avoid old hardware
        cmd.append("-c")
        cmd.append("has_avx2==True")
        # cmd.append("-c=has_avx2==True")
        # cmd.append("--role=Analysis")
        # cmd.append(" --disk=10GB " # comment out for test
        cmd.append("--expected-lifetime")
        cmd.append(opts.lifetime)
        # cmd.append("--expected-lifetime=%s" % opts.lifetime)
        cmd.append("--memory")
        cmd.append("%sMB" % str(opts.memory))
        # cmd.append("--memory=%sMB" % str(opts.memory))
        # configstring = ""
        # # the environments for the tunes to be applied
        # cmd.append(configstring)
        cmd.append("--tar_file_name")
        cmd.append("dropbox://%s" % os.path.join(opts.tardir, self.tarfile_name))
        # cmd.append("--tar_file_name=dropbox://%s" % os.path.join(opts.tardir, self.tarfile_name))
        cmd.append("--use-cvmfs-dropbox")
        # cmd.append("file:/" + os.environ["PWD"] + "/" + wrapper_name)
        cmd.append(str("file://%s" % os.path.join(os.getcwd(), wrapper_name)))
        # print(cmd + "\n")
        # print("done writing the jobsub command")
        # print("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~")
        return cmd

    def runCommands(self, opts):
        self.bad_playlists = []
        commands = self.commands
        print("================================================================================")

        print("running the commands")
        # Loop over the commands and clean up if needed
        for i in range(len(commands)):
            if i != 0:
                print(
                    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~"
                )
            print(">>>>>>>>>>>>>>>> try jobsub_submit for playlist %s" % self.playlist_list[i])
            command = commands[i]
            print(" ".join(command))
            tries = 1
            good = self.runOneCommand(
                wrapper_name=self.wrapper_names[i],
                cmd=command,
                opts=opts,
            )
            print("sleeping...")
            time.sleep(1)
            while not good:
                if tries == 3:
                    break
                tries += 1
                print("Failed, trying again...")
                good = self.runOneCommand(
                    wrapper_name=self.wrapper_names[i],
                    cmd=command,
                    opts=opts,
                )
                sleeptime = (tries - 1) * 10
                print("sleeping for %s seconds..." % (str(sleeptime)))
                time.sleep(sleeptime)
            if not good:
                print("Failed after", tries, "attempts. Will not try again")
                self.bad_playlists.append(self.playlist_list[i])
            if good:
                print("success after ", tries, " attempts.")
            # self.cleanupArea()
            print(
                ">>>>>>>>>>>>>>>> done with jobsub_submit for playlist %s" % self.playlist_list[i]
            )
        print("================================================================================")

        print("done running the commands")

    def runOneCommand(
        self,
        wrapper_name,
        cmd,
        opts,
    ):
        # if opts.debug:
        #     return
        sf = open(wrapper_name.replace(".sh", ".log"), "w")
        jg = open(wrapper_name.replace(".sh", ".job"), "w")
        jg.write(" ".join(cmd))
        jg.close()
        sf.write(" ".join(cmd))
        # os.system(cmd)
        answer = "failed"
        try:
            # answer = subprocess.popen(cmd).read()
            answer = subprocess.run(cmd)
        except:
            print("could not submit")
        # print("answer was", answer)
        # sf.write("\n")
        # sf.write("failed")
        # sf.close()
        if opts.debug:
            sf.write("\n")
            sf.write("failed")
            sf.close()
            # if answer == "failed":
            return False
        if answer.returncode != 0:
            sf.write("\n")
            sf.write("failed")
            sf.close()
            # if answer == "failed":
            return False
        else:
            sf.close()
            return True

    def cleanupArea(self, opts):
        """
        Clean up everything
        """
        # TODO clean up the tar
        print("cleaning up the local tar")
        # localtar = os.path.join(opts.tmpdir, self.tarfile_name)
        for tmptar in self.tarfilenames_list:
            localtar = tmptar
            print("rm %s" % localtar)
            if os.path.exists(localtar):
                os.remove(localtar)
        print("outputs will be in %s" % self.baseoutdir)
        # TODO clean up other things?
        return

    def createTarball(self, tmpdir):
        # Don't remake the tar if you have it already
        found = os.path.isfile(os.path.join(tmpdir, self.tarfile_name))
        if not found:
            # cmd = "tar -czf /exp/minerva/app/users/$USER/myareatar_%s.tar.gz %s"%(tag,basedir)
            print(" in directory", os.getcwd())
            print("")
            tarpath = os.path.join(tmpdir, self.tarfile_name)
            cmd = [
                "tar",
                "--exclude={*.git,*.png,*.pdf,*.gif,*.csv,*.tbz2}",
                "-zcf",
                tarpath,
                "./%s" % self.basedirbasename,
            ]
            # "tar --exclude={*.git,*.png,*.pdf,*.gif,*.csv,*.tbz2} -zcf  %s ./%s" % (
            #     tarpath,
            #     self.basedirbasename,
            # )
            print("Making tar", " ".join(cmd))
            subprocess.run(cmd)
            cmd2 = ["cp", tarpath, "%s" % (self.tardir)]
            # cmd2 = "cp %s %s/" % (tarpath, self.tardir)
            print("Copying tar", " ".join(cmd2))

            subprocess.run(cmd2)
            self.tarfile_ismade = True
            self.tarfilenames_list.append(tarpath)
            return self.tarfile_name

    def SetupBaseDirs(self, opts):
        """
        Setup the various directories you need
        """
        print("================================================================================")
        print("Setting up the directories for the base outdir and tar files")
        # First set up the out dir
        if not os.path.exists(opts.outdir) and not opts.debug:
            print("Looks like opts.outdir doesn't exist", opts.outdir, "...Making it now")
            os.makedirs(opts.outdir)
        self.baseoutdir = opts.outdir
        # This is the directory that has the stuff you want to run
        print("basedirpath", opts.basedirpath)
        print("")
        if not os.path.exists(opts.basedirpath):
            print("ERROR: --basedir seems not to exist", opts.basedirpath)
            print("")
            sys.exit(1)
        # This is the path up to that dir
        self.basedirbasepath = os.path.dirname(opts.basedirpath)
        # This is the name of the subdir
        self.basedirbasename = os.path.basename(opts.basedirpath)

        pathtoexe = os.path.join(opts.basedirpath, opts.rundir, opts.theexe)
        print(">>>>>> check the executable path structure ", pathtoexe, os.path.exists(pathtoexe))
        print("")
        pathtoconfig = os.path.join(opts.basedirpath, opts.rundir, opts.config) + ".json"
        print(">>>>>> check the configfile structure", pathtoconfig, os.path.exists(pathtoconfig))
        print("")
        if not (os.path.exists(pathtoconfig) and os.path.exists(pathtoexe)):
            print("ERROR: config or exe not where it should be in BASEDIR>RUNDIR>localpath")
            print("BASEDIR=", opts.basedirpath)
            print("RUNDIR=", os.path.join(opts.basedirpath, opts.rundir))
            sys.exit(1)
        else:
            print("config and exe seem to be in the right place relative to tarball")
            # tmp_mywrapper = open(tmp_wrapper_name, "w")
            self.pathtoexe = pathtoexe
            self.pathtoconfig = pathtoconfig
        print("================================================================================")

    def SetupSubDirs(self, opts, playlist, tag_name):
        # This is the output for each playlist
        print("setting up the sub out directories")
        suboutdir = os.path.join(opts.outdir, playlist + "_" + opts.sample + "_" + tag_name)
        print("sub outdir:", suboutdir)
        # Make outdir if not exist
        if not os.path.isdir(suboutdir) and not opts.debug:
            # print("make a new sub output dir", suboutdir)
            print("Couldn't find it, making it myself")
            os.makedirs(suboutdir)
        print("")
        return suboutdir

    def GetPlaylistLists(self, opts):
        playlist_list = [opts.playlist]
        # If you set it as full sample, do this
        if opts.playlist == "fullsample":
            playlist_list = [
                "minervame5A",
                "minervame6A",
                "minervame6B",
                "minervame6C",
                "minervame6D",
                "minervame6E",
                "minervame6F",
                "minervame6G",
                "minervame6H",
                "minervame6I",
                "minervame6J",
            ]
        # If you don't want cleanup, just return this list
        if opts.docleanup == "NONE":
            print("Running these playlists", playlist_list)
            self.playlist_list = playlist_list
            return playlist_list
        print("Doing cleanup for missed jobs...")
        # If you have clean up chosen, you can check a few options
        # If there's no outdir at all, then you haven't run this yet, just do the requested playlist
        if not os.path.exists(opts.outdir):
            print(
                "\tCouldn't find the base outdir, so just running requested playlists:",
                playlist_list,
            )
            self.playlist_list = playlist_list
            return playlist_list

        # This is where the playlists you don't need to cleanup go
        found_playlists = []
        # If you want to check just the outdir
        if opts.docleanup in ["outdirs", "outroot"]:
            if opts.docleanup == "outdirs":
                print("For cleanup, checking for out sub directories...")
            if opts.docleanup == "outroot":
                print("For cleanup, checking for out root files...")
            dir_list = os.scandir(opts.outdir)
            # Look at everything in the output
            for entry in dir_list:
                # check if there's an outdir for each playlist
                for playlist in self.fullsample:
                    tmp_name = "%s_%s_%s" % (playlist, opts.sample, self.tag_name)
                    if entry.is_dir() and tmp_name in entry.name:
                        # If just doing outdirs, then add the playlist and keep going
                        if opts.docleanup == "outdirs":
                            found_playlists.append(playlist)
                            continue
                        # If doing outroot files, check those exist too
                        subdir_list = os.scandir(entry.path)
                        for subentry in subdir_list:
                            if subentry.is_file() and ".root" in subentry.name:
                                # If it does, add it to the list of good playlists
                                found_playlists.append(playlist)

        # If you want to check just submit scripts
        if opts.docleanup == "submitscripts":
            print("For cleanup, checking for failed jobsub_submits...")
            cwd_dir_list = os.scandir(os.getcwd())
            print(self.fullsample)
            for entry in cwd_dir_list:
                for playlist in self.fullsample:
                    tmp_wrapper_basename = "%s_%s_%s_%s_%s_wrapper_%s" % (
                        opts.stage,
                        playlist,
                        opts.model,
                        opts.warp,
                        opts.sample,
                        self.tag_name,  # this should not have the time stamp on it
                    )
                    if ".log" not in entry.name:
                        continue
                    if tmp_wrapper_basename not in entry.name:
                        continue
                    with open(entry.path) as f:
                        for line in f:
                            pass
                        if line != "failed":
                            if playlist not in found_playlists:
                                found_playlists.append(playlist)
                        else:
                            print("possible failed playlist %s" % playlist)
        print("\tFound these playlists:", found_playlists)
        playlist_list = [
            playlist for playlist in self.fullsample if playlist not in found_playlists
        ]
        print(
            "\tCouldn't find these missing playlists while doing a cleanup run:",
            playlist_list,
        )
        self.playlist_list = playlist_list
        return playlist_list
        # return
        # if opts.playlist == "cleanup":
        #     # If nothing is in the output, just do all the playlists
        #     if not os.path.exists(opts.outdir) and not opts.debug:
        #         self.playlist_list = self.fullsample
        #         return
        #     found_playlists = []
        #     if not opts.debug:
        #         dir_list = os.scandir(opts.outdir)
        #         # Look at everything in the output
        #         for entry in dir_list:
        #             # check if there's an outdir for each playlist
        #             for playlist in self.fullsample:
        #                 tmp_name = "%s_%s_%s" % (playlist, opts.sample, self.tag_name)
        #                 if entry.is_dir() and tmp_name in entry.name:
        #                     # if there is, check that it has an output in it
        #                     subdir_list = os.scandir(entry.path)
        #                     for subentry in subdir_list:
        #                         if subentry.is_file() and ".root" in subentry.name:
        #                             # If it does, add it to the list of good playlists
        #                             found_playlists.append(playlist)
        #     # Also, check the logs from the jobsubmit
        #     print("checking failed job submissions")
        #     cwd_dir_list = os.scandir(os.getcwd())
        #     print(self.fullsample)
        #     for entry in cwd_dir_list:
        #         for playlist in self.fullsample:
        #             tmp_wrapper_basename = "%s_%s_%s_%s_%s_wrapper_%s" % (
        #                 opts.stage,
        #                 playlist,
        #                 opts.model,
        #                 opts.warp,
        #                 opts.sample,
        #                 self.tag_name,  # this should not have the time stamp on it
        #             )
        #             if ".log" not in entry.name:
        #                 continue
        #             if tmp_wrapper_basename not in entry.name:
        #                 continue
        #             with open(entry.path) as f:
        #                 for line in f:
        #                     pass
        #                 if line != "failed":
        #                     if playlist not in found_playlists:
        #                         found_playlists.append(playlist)
        #                 else:
        #                     print("possible failed playlist %s" % playlist)
        #     # Make a list of playlists of everything missing
        #     self.playlist_list = [
        #         playlist for playlist in self.fullsample if playlist not in found_playlists
        #     ]
        #     print(
        #         "Couldn't find these missing playlists while doing a cleanup run",
        #         self.playlist_list,
        #     )

        #     return
        # else:
        #     self.playlist_list = [opts.playlist]

    # write a line to the wrapper, make certain it is properly terminated
    def writewrap(self, mywrapper, text):
        mywrapper.write("echo '#cmd: \t%s'\n" % (text.replace("\n", "")))
        mywrapper.write("%s\n" % (text))

    # this is for CCQEMAT
    def writeCCQEMAT(self, mywrapper, opts, theoutdir, tag):
        self.writewrap(mywrapper, 'echo "go to scratch dir and run it"\n')
        self.writewrap(mywrapper, "cd $_CONDOR_SCRATCH_DIR\n")
        # tell it where to find the code to run
        self.writewrap(mywrapper, "export CCQEMAT=$RUNDIR\n")
        self.writewrap(mywrapper, 'echo "check on weights" $MPARAMFILESROOT\n')
        self.writewrap(mywrapper, 'echo " check on CCQEMAT" $CCQEMAT')
        self.writewrap(mywrapper, "export MYPLAYLIST=" + opts.playlist + "\n")
        self.writewrap(mywrapper, "export MYSAMPLE=" + opts.sample + "\n")
        self.writewrap(mywrapper, "export MYMODEL=" + opts.model + "\n")
        self.writewrap(mywrapper, "export MYWARP=" + opts.warp + "\n")
        theexe = opts.theexe
        mylog = "%s_%s_%s.log" % (
            os.path.basename(opts.theexe),
            os.path.basename(opts.config),
            tag,
        )
        self.writewrap(
            mywrapper,
            os.path.join("time $RUNDIR", opts.theexe)
            + " "
            + os.path.join("$RUNDIR", opts.config)
            + " "
            + opts.prescale
            + " >& %s \n" % (mylog),
        )
        self.writewrap(mywrapper, "cat " + mylog + "\n")
        self.writewrap(mywrapper, 'echo "run returned " $?\n')
        self.writewrap(mywrapper, "ls -lrt\n")
        if not opts.debug:
            # self.writewrap(mywrapper,"echo \"ifdh cp -D *.root "+theoutdir+"\"\n")
            self.writewrap(mywrapper, "ifdh cp -D *.root " + theoutdir + "/\n")

            self.writewrap(mywrapper, 'echo "ifdh returned " $?\n')
            # self.writewrap(mywrapper,"echo \"ifdh cp -D "+mylog+ " " + theoutdir +"\"\n")
            self.writewrap(mywrapper, "ifdh cp -D %s %s/\n" % (mylog, theoutdir))
            self.writewrap(mywrapper, 'echo "ifdh returned " $?\n')
        # self.writewrap(mywrapper,"env | grep -v ups\n")

    # Define function to unpack tarball
    # it is now unpacked for you but is in cvmfs which is readonly
    def writeTarballProceedure(self, mywrapper, basedir):
        print("I will be making the tarball upacking with this version")
        print("Path is", basedir)
        self.writewrap(mywrapper, "cd $INPUT_TAR_DIR_LOCAL\n")
        self.writewrap(mywrapper, "ls\n")


def main():
    print("\n--------------------------------------------------------------------------------")
    print(">>>>>>>>>>>>>>>>>>>>>>>>> SubmitJobsToGrid_MAT_new.py <<<<<<<<<<<<<<<<<<<<<<<<<<")
    print("--------------------------------------------------------------------------------\n")
    _user_ = os.getenv("USER")
    usage = "usage: %prog[opts]"

    parser = OptionParser(usage=usage)
    writeOptions(parser)

    opts, args = parser.parse_args()
    js = JobSubmitter(opts)
    js.runCommands(opts=opts)
    js.cleanupArea(opts=opts)
    time.sleep(1)
    if "bad_playlists" in js:
        if len(js.bad_playlists) != 0:
            print("Couldn't run all requested playlists. The bad playlists were:")
            for playlist in js.bad_playlists:
                print(playlist)
    print("done! :)")


if __name__ == "__main__":
    main()
