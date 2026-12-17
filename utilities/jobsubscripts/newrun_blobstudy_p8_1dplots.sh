#export _CONDOR_SCRATCH_DIR=$PWD
#export INPUT_TAR_DIR_LOCAL=$APP

# example test batch job to run on minervagpvm01 to run CCQEMAT
# other option (not tested yet) is the EventLoop from the tutorial

# type python $APP/NEWMAT/CCQENu/utilities/SubmitJobsToGrid_MAT.py to see the option descriptions
# here my release is in $APP/NEWMAT - your mileage may differ

# ==========
# This is shared across all of these jobs
export baseOUTDIR=${SCRATCH}/eventloopout/thesis/blobstudies/December2026/trying
# export baseOUTDIR=${SCRATCH}/test/December2026
export mylifetime=24h
export mymemory=4000
export mysetupscript=CCQENu/utilities/setup_batch_mat9_p8.sh
export myplaylist=fullsample
# export myplaylist=minervame5A
# ======= First do all blobs
# QElike

export myconfigfile=nhv/config/thesis/AntiNu_v15_thesis_grid_blobs1D_all

export MYWARP=none
export MYSAMPLE=QElike
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export mytag=${basetag}_blobstudy_plots1d_nocuts_allblobs_new
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/allblobs/plots1d/

python ${WHEREIPUTMYCODE}/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py \
    --stage=CCQEMAT \
    --outdir=${OUTDIR} \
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
    # --docleanup=$mycleanup \
    # --debug
    # --notimestamp

# QElike1track
export MYWARP=none
export MYSAMPLE=QElike1track
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export mytag=${basetag}_blobstudy_plots1d_nocuts_allblobs_new
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/allblobs/plots1d/

python ${WHEREIPUTMYCODE}/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py \
    --stage=CCQEMAT \
    --outdir=${OUTDIR} \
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
    # --docleanup=$mycleanup \
    # --debug
    # --notimestamp

# QElike2track
export MYWARP=none
export MYSAMPLE=QElike2track
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export mytag=${basetag}_blobstudy_plots1d_nocuts_allblobs_new
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/allblobs/plots1d/

python ${WHEREIPUTMYCODE}/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py \
    --stage=CCQEMAT \
    --outdir=${OUTDIR} \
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
    # --docleanup=$mycleanup \
    # --debug
    # --notimestamp

# ======= Next do 2d
# QElike
export myconfigfile=nhv/config/thesis/AntiNu_v15_thesis_grid_blobs1D_2d

export MYWARP=none
export MYSAMPLE=QElike
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export mytag=${basetag}_blobstudy_plots1d_nocuts_2dblobs_new
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/2dblobs/plots1d/

python ${WHEREIPUTMYCODE}/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py \
    --stage=CCQEMAT \
    --outdir=${OUTDIR} \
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
    # --docleanup=$mycleanup \
    # --debug
    # --notimestamp

# QElike1track
export MYWARP=none
export MYSAMPLE=QElike1track
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export mytag=${basetag}_blobstudy_plots1d_nocuts_2dblobs_new
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/2dblobs/plots1d/

python ${WHEREIPUTMYCODE}/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py \
    --stage=CCQEMAT \
    --outdir=${OUTDIR} \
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
    # --docleanup=$mycleanup \
    # --debug
    # --notimestamp

# QElike2track
export MYWARP=none
export MYSAMPLE=QElike2track
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export mytag=${basetag}_blobstudy_plots1d_nocuts_2dblobs_new
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/2dblobs/plots1d/

python ${WHEREIPUTMYCODE}/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py \
    --stage=CCQEMAT \
    --outdir=${OUTDIR} \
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
    # --docleanup=$mycleanup \
    # --debug
    # --notimestamp


# ======= Next do 3d
# QElike
export myconfigfile=nhv/config/thesis/AntiNu_v15_thesis_grid_blobs1D_3d

export MYWARP=none
export MYSAMPLE=QElike
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export mytag=${basetag}_blobstudy_plots1d_nocuts_3dblobs_new
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/3dblobs/plots1d/

python ${WHEREIPUTMYCODE}/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py \
    --stage=CCQEMAT \
    --outdir=${OUTDIR} \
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
    # --docleanup=$mycleanup \
    # --debug
    # --notimestamp

# QElike1track
export MYWARP=none
export MYSAMPLE=QElike1track
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export mytag=${basetag}_blobstudy_plots1d_nocuts_3dblobs_new
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/3dblobs/plots1d/

python ${WHEREIPUTMYCODE}/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py \
    --stage=CCQEMAT \
    --outdir=${OUTDIR} \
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
    # --docleanup=$mycleanup \
    # --debug
    # --notimestamp

# QElike2track
export MYWARP=none
export MYSAMPLE=QElike2track
export MYMODEL=MnvTunev2.0.1
export basetag=${MYMODEL}_${MYSAMPLE}
export mytag=${basetag}_blobstudy_plots1d_nocuts_3dblobs_new
export OUTDIR=${baseOUTDIR}/${MYSAMPLE}/3dblobs/plots1d/

python ${WHEREIPUTMYCODE}/CCQENu/utilities/SubmitJobsToGrid_MAT_new.py \
    --stage=CCQEMAT \
    --outdir=${OUTDIR} \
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
    # --docleanup=$mycleanup \
    # --debug
    # --notimestamp
 