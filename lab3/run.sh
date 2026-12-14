#!/bin/bash
#SBATCH --job-name=matMulMPI
#SBATCH --time=00:25:00
#SBATCH --nodes=1
#SBATCH --ntasks-per-node=8
#SBATCH --partition batch

module load intel/icc18 intel/mpi5
python3 Verify.py
