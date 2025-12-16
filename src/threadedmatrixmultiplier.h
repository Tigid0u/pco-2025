#ifndef THREADEDMATRIXMULTIPLIER_H
#define THREADEDMATRIXMULTIPLIER_H

#include <pcosynchro/pcoconditionvariable.h>
#include <pcosynchro/pcohoaremonitor.h>
#include <pcosynchro/pcomutex.h>
#include <pcosynchro/pcosemaphore.h>
#include <pcosynchro/pcothread.h>
#include <vector>

#include "abstractmatrixmultiplier.h"
#include "matrix.h"
#include "simplematrixmultiplier.h"

///
/// A class that holds the necessary parameters for a thread to do a job.
///
template <class T> class ComputeParameters {
public:
  const SquareMatrix<T> *A;
  const SquareMatrix<T> *B;
  SquareMatrix<T> *C;

  /* Maybe some parameters */
  PcoSemaphore *computeSync;
};

/// As a suggestion, a buffer class that could be used to communicate between
/// the workers and the main thread...
///
/// Here we only wrote two potential methods, but there could be more at the
/// end...
///
template <class T> class Buffer : PcoHoareMonitor {
public:
  int nbJobFinished{0}; // Keep this updated
  /* Maybe some parameters */
  std::queue<ComputeParameters<T>> jobs;
  Condition waitNotEmpty;

  ///
  /// \brief Sends a job to the buffer
  /// \param Reference to a ComputeParameters object which holds the necessary
  /// parameters to execute a job
  ///
  void sendJob(ComputeParameters<T> params) {
    monitorIn();
    this->jobs.push(params);
    signal(waitNotEmpty);
    monitorOut();
  }

  ///
  /// \brief Requests a job to the buffer
  /// \param Reference to a ComputeParameters object which holds the necessary
  /// parameters to execute a job
  /// \return true if a job is available, false otherwise
  ///
  bool getJob(ComputeParameters<T> &parameters) {
    monitorIn();
    if (jobs.size() == 0) {
      wait(waitNotEmpty);
    }
    // Retrieve the job at the output of the queue
    parameters = jobs.front();

    // Remove the given job from the queue
    jobs.pop();
    monitorOut();
    return true;
  }

  /* Maybe more methods */
};

///
/// A multi-threaded multiplicator. multiply() should at least be reentrant.
/// It is up to you to offer a very good parallelism.
///
template <class T>
class ThreadedMatrixMultiplier : public AbstractMatrixMultiplier<T> {

public:
  ///
  /// \brief ThreadedMatrixMultiplier
  /// \param nbThreads Number of threads to start
  /// \param nbBlocksPerRow Default number of blocks per row, for compatibility
  /// with SimpleMatrixMultiplier
  ///
  /// The threads shall be started from the constructor
  ///
  ThreadedMatrixMultiplier(int nbThreads, int nbBlocksPerRow = 0)
      : nbThreads(nbThreads), nbBlocksPerRow(nbBlocksPerRow) {
    // TODO
  }

  ///
  /// In this destructor we should ask for the termination of the computations.
  /// They could be aborted without ending into completion. All threads have to
  /// be
  ///
  ~ThreadedMatrixMultiplier() {
    // TODO
  }

  ///
  /// \brief multiply
  /// \param A First matrix
  /// \param B Second matrix
  /// \param C Result of AxB
  ///
  /// For compatibility reason with SimpleMatrixMultiplier
  void multiply(const SquareMatrix<T> &A, const SquareMatrix<T> &B,
                SquareMatrix<T> &C) override {
    multiply(A, B, C, nbBlocksPerRow);
  }

  ///
  /// \brief multiply
  /// \param A First matrix
  /// \param B Second matrix
  /// \param C Result of AxB
  /// \param nbBlocksPerRow Number of blocks per row (or columns)
  ///
  /// Executes the multithreaded computation, by decomposing the matrices into
  /// blocks. nbBlocksPerRow must divide the size of the matrix.
  ///
  void multiply(const SquareMatrix<T> &A, const SquareMatrix<T> &B,
                SquareMatrix<T> &C, int nbBlocksPerRow) {
    // TODO : Get rid of the next lines and do something meaningful
    PcoSemaphore waitJobsFinished(0);

    // Decompose A and B matrices into smaller matrices
    SquareMatrix<SquareMatrix<T>> AA, BB;
    decomposeMatrix(A, AA, nbBlocksPerRow);
    decomposeMatrix(B, BB, nbBlocksPerRow);

    for (int i = 0; i < nbBlocksPerRow; i++) {
      for (int j = 0; j < nbBlocksPerRow; j++) {
        std::vector<SquareMatrix<T>> jobsResults(nbBlocksPerRow);
        // Sends the jobs required to compute A_ik x B_kj
        for (int k = 0; k < nbBlocksPerRow; k++) {
          this->buf.sendJob({&AA.element(k, j), &BB.element(i, k),
                             &jobsResults[k], &waitJobsFinished});
        }
        // Wait for all the jobs to complete
        for (int l = 0; l < nbBlocksPerRow; ++l) {
          waitJobsFinished.acquire();
        }
        // Add all resulting jobs matrices together
        SquareMatrix<T> res(nbBlocksPerRow);
        sumMatrices(jobsResults, res);

        // Set element value in resulting matrix
        for (int x = 0; x < nbBlocksPerRow; ++x) {
          for (int y = 0; y < nbBlocksPerRow; ++y) {
            C.setElement(i * nbBlocksPerRow * nbBlocksPerRow + x,
                         j * nbBlocksPerRow * nbBlocksPerRow + y,
                         res.element(x, y));
          }
        }
        // TODO: Fix matrix declarations to include dimensions via constructor
        // TODO: Test algorithm, not tested yet ! I don't think it compiles for
        // now.
      }
    }
  }

  void threadTask() {
    SimpleMatrixMultiplier<T> smm;
    ComputeParameters<T> cp;

    while (!PcoThread::thisThread()->stopRequested()) {
      // Get a job from the buffer, this might be blocking if there's no job
      // available.
      this->buf.getJob(cp);

      // Calculate the matrix multiplitcation
      smm.multiply(cp.A, cp.B, cp.C);

      cp.computeSync->release();
    }
  }

protected:
  int nbThreads;
  int nbBlocksPerRow;
  Buffer<T> buf;

  // Divide a matrix in nbBlocksPerRow
  void decomposeMatrix(const SquareMatrix<T> &m,
                       SquareMatrix<SquareMatrix<T>> &res, int nbBlocksPerRow) {
    for (int i = 0; i < m.size(); ++i) {
      for (int j = 0; j < m.size(); ++j) {
        res.element(i / nbBlocksPerRow, j / nbBlocksPerRow)
            .setElement(i / nbBlocksPerRow, j / nbBlocksPerRow,
                        m.element(i, j));
      }
    }
  }
  // Add a vector of matrices into one matrix
  void sumMatrices(const std::vector<SquareMatrix<T>> &matrices,
                   SquareMatrix<T> &res) {
    for (int i = 0; i < res.size(); ++i) {
      for (int j = 0; j < res.size(); ++j) {
        T result = 0.0;
        for (int k = 0; k < matrices.size(); ++k) {
          result += matrices[k].element(i, j);
        }
        res.setElement(i, j, result);
      }
    }
  }
};

#endif // THREADEDMATRIXMULTIPLIER_H
