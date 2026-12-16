#export _CONDOR_SCRATCH_DIR=$PWD
#export INPUT_TAR_DIR_LOCAL=$APP

# example test batch job to run on minervagpvm01 to run CCQEMAT
# other option (not tested yet) is the EventLoop from the tutorial

# type python $APP/NEWMAT/CCQENu/utilities/SubmitJobsToGrid_MAT.py to see the option descriptions
# here my release is in $APP/NEWMAT - your mileage may differ

# ==========

# QElike
export OUTDIR=${SCRATCH}/eventloopout/thesis
export lifetime=24h
export memory=4000
export setupscript=CCQENu/utilities/setup_batch_mat9_p8.sh

export MYSAMPLE=QElike
export MYWARP=none
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}

export configfile=nhv/config/thesis/AntiNu_v15_thesis_grid
export playlist=minervame5A

python $WHEREIPUTMYCODE/CCQENu/utilities/SubmitJobsToGrid_MAT.py --stage=CCQEMAT --outdir=${OUTDIR} \
 --basedir=$WHEREIPUTMYCODE --rundir=CCQENu/make_hists --playlist=$playlist --model=${MYMODEL} --warp=${MYWARP} --tag=$basetag \
 --mail --prescale=1 --config=$configfile --exe=sidebands_v2 --setup=$setupscript \
 --tmpdir=/exp/minerva/data/users/nvaughan/tmp --expected-lifetime=$lifetime --memory=$memory --sample=${MYSAMPLE} #--debug --notimestamp

# # This copies the current script to the outdir, useful to rerun things maybe
# cp "$0" ${OUTDIR}/subscript
