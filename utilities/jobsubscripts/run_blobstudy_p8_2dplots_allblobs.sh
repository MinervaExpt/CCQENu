#export _CONDOR_SCRATCH_DIR=$PWD
#export INPUT_TAR_DIR_LOCAL=$APP

# example test batch job to run on minervagpvm01 to run CCQEMAT
# other option (not tested yet) is the EventLoop from the tutorial

# type python $APP/NEWMAT/CCQENu/utilities/SubmitJobsToGrid_MAT.py to see the option descriptions
# here my release is in $APP/NEWMAT - your mileage may differ

# ==========

# QElike
export baseOUTDIR=${SCRATCH}/eventloopout/thesis/blobstudies/December2026
export lifetime=24h
export memory=4000
export setupscript=${UTILITIES}/setup_batch_mat9_p8.sh

export playlist=minervame5A
export configfile=nhv/config/thesis/AntiNu_v15_thesis_grid_blobsHD_all

export MYWARP=none
export MYSAMPLE=QElike
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export tag=${basetag}_blobstudy_plots2d_nocuts_allblobs
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/allblobs/plots2d

python $WHEREIPUTMYCODE/CCQENu/utilities/SubmitJobsToGrid_MAT.py --stage=CCQEMAT --outdir=${OUTDIR} \
 --basedir=$WHEREIPUTMYCODE --rundir=CCQENu/make_hists --playlist=$playlist --model=${MYMODEL} --warp=${MYWARP} --tag=$tag \
 --mail --prescale=1 --config=$configfile --exe=sidebands_v2 --setup=$setupscript \
 --tmpdir=/exp/minerva/data/users/nvaughan/tmp --expected-lifetime=$lifetime --memory=$memory --sample=${MYSAMPLE} #--debug --notimestamp

export MYWARP=none
export MYSAMPLE=QElike1track
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export tag=${basetag}_blobstudy_plots2d_nocuts_allblobs
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/allblobs/plots2d

python $WHEREIPUTMYCODE/CCQENu/utilities/SubmitJobsToGrid_MAT.py --stage=CCQEMAT --outdir=${OUTDIR} \
 --basedir=$WHEREIPUTMYCODE --rundir=CCQENu/make_hists --playlist=$playlist --model=${MYMODEL} --warp=${MYWARP} --tag=$tag \
 --mail --prescale=1 --config=$configfile --exe=sidebands_v2 --setup=$setupscript \
 --tmpdir=/exp/minerva/data/users/nvaughan/tmp --expected-lifetime=$lifetime --memory=$memory --sample=${MYSAMPLE} #--debug --notimestamp

export MYWARP=none
export MYSAMPLE=QElike2track
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export tag=${basetag}_blobstudy_plots2d_nocuts_allblobs
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/allblobs/plots2d

python $WHEREIPUTMYCODE/CCQENu/utilities/SubmitJobsToGrid_MAT.py --stage=CCQEMAT --outdir=${OUTDIR} \
 --basedir=$WHEREIPUTMYCODE --rundir=CCQENu/make_hists --playlist=$playlist --model=${MYMODEL} --warp=${MYWARP} --tag=$tag \
 --mail --prescale=1 --config=$configfile --exe=sidebands_v2 --setup=$setupscript \
 --tmpdir=/exp/minerva/data/users/nvaughan/tmp --expected-lifetime=$lifetime --memory=$memory --sample=${MYSAMPLE} #--debug --notimestamp

# This copies the current script to the outdir, useful to rerun things maybe
cp "$0" ${OUTDIR}/subscript
