/**
 * @brief Muli-threaded matrix multiplier implementation
 *
 * @author Nolan Evard
 * @author Alberto De Sousa Lopes
 *
 * @version 1.0
 **/

#ifndef THREADEDMATRIXMULTIPLIER_H
#define THREADEDMATRIXMULTIPLIER_H

#include <memory>
#include <pcosynchro/pcoconditionvariable.h>
#include <pcosynchro/pcohoaremonitor.h>
#include <pcosynchro/pcomutex.h>
#include <pcosynchro/pcosemaphore.h>
#include <pcosynchro/pcothread.h>
#include <vector>

#include "abstractmatrixmultiplier.h"
#include "matrix.h"
#include "simplematrixmultiplier.h"

// Type alias for the matrix of matrices. This is required because SquareMatrix
// class only returns elements by copy of the value. This implies that
// SquareMatrix<SquareMatrix<T>> cannot be used to store a matrix of matrices.

// Source: https://stackoverflow.com/a/3591068
template <typename T>
using MatrixOfMatrices = std::vector<std::vector<SquareMatrix<T>>>;

///
/// A class that holds the necessary parameters for a thread to do a job.
///
template <class T> class ComputeParameters {
public:
  std::vector<SquareMatrix<T> *> A;
  std::vector<SquareMatrix<T> *> B;
  SquareMatrix<T> *C;

  /* Maybe some parameters */
  PcoSemaphore *computeSync;
  int blockSize;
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
  int nbWaiting = 0;
  bool stop = false;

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

    // Check for stop requested
    if (jobs.size() == 0) {
      ++nbWaiting;
      wait(waitNotEmpty);
      if (stop) {
        monitorOut();
        return false;
      }
      --nbWaiting;
    }
    // Retrieve the job at the output of the queue
    parameters.A = jobs.front().A;
    parameters.B = jobs.front().B;
    parameters.C = jobs.front().C;
    parameters.computeSync = jobs.front().computeSync;
    parameters.blockSize = jobs.front().blockSize;

    // Remove the given job from the queue
    jobs.pop();
    monitorOut();
    return true;
  }

  /* Maybe more methods */

  // Release all waiting threads in case a stop is requested
  void requestStop() {
    monitorIn();
    stop = true;
    for (int i = 0; i < nbWaiting; ++i) {
      signal(waitNotEmpty);
    }
    monitorOut();
  }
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
  ThreadedMatrixMultiplier(int nbThreads, int nbBlocksPerRow = 1)
      : nbThreads(nbThreads), nbBlocksPerRow(nbBlocksPerRow) {
    // TODO

    // Verify the validity of the parameters
    if (nbBlocksPerRow <= 0) {
      throw std::invalid_argument("nbBlocksPerRow must be greater than 0");
    } else if (nbThreads <= 0) {
      throw std::invalid_argument("nbThreads must be greater than 0");
    }

    for (int i = 0; i < nbThreads; ++i) {
      // Repris du labo 5
      this->threads.emplace_back(std::make_unique<PcoThread>(
          &ThreadedMatrixMultiplier<T>::threadTask, this));
    }
  }

  ///
  /// In this destructor we should ask for the termination of the computations.
  /// They could be aborted without ending into completion. All threads have to
  /// be
  ///
  ~ThreadedMatrixMultiplier() {
    // TODO
    for (int i = 0; i < nbThreads; ++i) {
      this->threads[i]->requestStop();
    }

    // Request the buffer to release all stuck threads
    this->buf.requestStop();

    for (int i = 0; i < nbThreads; ++i) {
      this->threads[i]->join();
    }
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

    // Verify the validity of the parameters
    if (nbBlocksPerRow <= 0) {
      throw std::invalid_argument(
          "[multiply] nbBlocksPerRow must be greater than 0");
    } else if (A.size() == 0 || B.size() == 0 || C.size() == 0) {
      throw std::invalid_argument("Matrices must be non-empty");
    } else if (A.size() != B.size() || A.size() != C.size()) {
      throw std::invalid_argument("Matrices must be of the same size");
    } else if (A.size() % nbBlocksPerRow != 0) {
      throw std::invalid_argument(
          "nbBlocksPerRow must divide the size of the matrices");
    }

    int blockSize = C.size() / nbBlocksPerRow;

    // Decompose A and B matrices into smaller matrices
    MatrixOfMatrices<T> AA(nbBlocksPerRow,
                           std::vector<SquareMatrix<T>>(
                               nbBlocksPerRow, SquareMatrix<T>(blockSize)));
    MatrixOfMatrices<T> BB(nbBlocksPerRow,
                           std::vector<SquareMatrix<T>>(
                               nbBlocksPerRow, SquareMatrix<T>(blockSize)));
    decomposeMatrix(A, AA, blockSize);
    decomposeMatrix(B, BB, blockSize);

    // Matrix that will collect the results of each block multiplication
    std::vector<std::vector<SquareMatrix<T>>> CC(
        nbBlocksPerRow, std::vector<SquareMatrix<T>>(
                            nbBlocksPerRow, SquareMatrix<T>(blockSize)));

    for (int i = 0; i < nbBlocksPerRow; i++) {
      for (int j = 0; j < nbBlocksPerRow; j++) {
        // Prepare the compute parameters for the job
        ComputeParameters<T> cp;
        cp.C = &CC[i][j];
        cp.computeSync = &waitJobsFinished;
        cp.blockSize = blockSize;

        // In the matrix element(x,y), x is the column and y is the row but in
        // the decomposition we did, the first index is the row and the second
        // is the column. We need to swap them when creating the job.
        for (int k = 0; k < nbBlocksPerRow; k++) {
          cp.A.push_back(&AA[k][j]);
          cp.B.push_back(&BB[i][k]);
        }

        buf.sendJob(cp);
      }
    }

    // Wait for all jobs to be finished
    for (int i = 0; i < nbBlocksPerRow * nbBlocksPerRow; ++i) {
      waitJobsFinished.acquire();
    }

    // Recompose the C matrix from the CC blocks
    for (int i = 0; i < C.size(); ++i) {
      for (int j = 0; j < C.size(); ++j) {
        C.setElement(i, j,
                     CC[i / blockSize][j / blockSize].element(i % blockSize,
                                                              j % blockSize));
      }
    }
  }

  /**
   * @brief The task executed by each thread / worker
   **/
  void threadTask() {
    SimpleMatrixMultiplier<T> smm;
    ComputeParameters<T> cp;

    while (!PcoThread::thisThread()->stopRequested()) {
      // Get a job from the buffer, this might be blocking if there's no job
      // available. If it returns false it means the buffer had to free the
      // thread and the compute parameters state is undefined.
      if (!this->buf.getJob(cp)) {
        return;
      }

      SquareMatrix<T> temp(cp.blockSize);

      // Calculate the matrix multiplitcation
      for (size_t k = 0; k < cp.A.size(); ++k) {
        smm.multiply(*cp.A[k], *cp.B[k], temp);
        sumMatrices(*cp.C, temp);
      }

      cp.computeSync->release();

      this->buf.nbJobFinished++;
    }
  }

protected:
  int nbThreads;
  int nbBlocksPerRow;
  Buffer<T> buf;
  // Repris du labo 5
  std::vector<std::unique_ptr<PcoThread>> threads;

  /**
   * @brief Decomposes a matrix into smaller block matrices
   *
   * @param m The matrix to decompose
   * @param res The resulting matrix of matrices
   **/
  void decomposeMatrix(const SquareMatrix<T> &m, MatrixOfMatrices<T> &res,
                       int blockSize) {
    for (int i = 0; i < m.size(); ++i) {
      for (int j = 0; j < m.size(); ++j) {
        res[i / blockSize][j / blockSize].setElement(
            i % blockSize, j % blockSize, m.element(i, j));
      }
    }
  }
  /**
   * @brief Sums two matrices and stores the result in the first matrix
   * @param res The matrix to store the result
   * @param A The matrix to add
   **/
  static void sumMatrices(SquareMatrix<T> &res, const SquareMatrix<T> &A) {
    for (int i = 0; i < res.size(); ++i) {
      for (int j = 0; j < res.size(); ++j) {
        res.setElement(i, j, res.element(i, j) + A.element(i, j));
      }
    }
  }
};

#endif // THREADEDMATRIXMULTIPLIER_H
