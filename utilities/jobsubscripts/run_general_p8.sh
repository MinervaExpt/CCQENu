#export _CONDOR_SCRATCH_DIR=$PWD
#export INPUT_TAR_DIR_LOCAL=$APP

# example test batch job to run on minervagpvm01 to run CCQEMAT
# other option (not tested yet) is the EventLoop from the tutorial

# type python $APP/NEWMAT/CCQENu/utilities/SubmitJobsToGrid_MAT.py to see the option descriptions
# here my release is in $APP/NEWMAT - your mileage may differ

# ==========

# QElike
export baseOUTDIR=${SCRATCH}/test/eventloopout/thesis/December2026
export mylifetime=24h
export mymemory=4000
export mysetupscript=CCQENu/utilities/setup_batch_mat9_p8.sh

export myplaylist=fullsample

export MYWARP=none
export MYSAMPLE=QElike
export MYMODEL=MnvTunev2.0.1
export mybasetag=${MYMODEL}_${MYSAMPLE}
export myconfigfile=nhv/config/thesis/AntiNu_v15_thesis_grid
export mytag=${mybasetag}_general
export OUTDIR=${baseOUTDIR}/general/${MYSAMPLE}

# python $WHEREIPUTMYCODE/CCQENu/utilities/SubmitJobsToGrid_MAT.py --stage=CCQEMAT --outdir=${OUTDIR} \
#  --basedir=$WHEREIPUTMYCODE --rundir=CCQENu/make_hists --playlist=$myplaylist --model=${MYMODEL} --warp=${MYWARP} --tag=$basetag \
#  --mail --prescale=1 --config=$myconfigfile --exe=sidebands_v2 --setup=$setupscript \
#  --tmpdir=/exp/minerva/data/users/nvaughan/tmp --expected-lifetime=$lifetime --memory=$memory --sample=${MYSAMPLE} #--debug --notimestamp

python3 $WHEREIPUTMYCODE/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py --stage=CCQEMAT  --outdir=${OUTDIR} \
    --basedir=$WHEREIPUTMYCODE \
    --rundir=CCQENu/make_hists \
    --playlist=$myplaylist \
    --model=${MYMODEL} \
    --warp=${MYWARP} \
    --tag=$mytag \
    --mail \
    --prescale=1 \
    --config=$myconfigfile \
    --exe=sidebands_v2 \
    --setup=$mysetupscript \
    --tmpdir=/exp/minerva/data/users/nvaughan/tmp \
    --sametar \
    --expected-lifetime=$mylifetime \
    --memory=$mymemory \
    --sample=${MYSAMPLE} \
    # --debug
    # --notimestamp

# # This copies the current script to the outdir, useful to rerun things maybe
# cp "$0" ${OUTDIR}/subscript
