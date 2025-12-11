#ifndef THREADEDMATRIXMULTIPLIER_H
#define THREADEDMATRIXMULTIPLIER_H

#include <pcosynchro/pcoconditionvariable.h>
#include <pcosynchro/pcohoaremonitor.h>
#include <pcosynchro/pcomutex.h>
#include <pcosynchro/pcosemaphore.h>
#include <pcosynchro/pcothread.h>

#include "abstractmatrixmultiplier.h"
#include "matrix.h"

///
/// A class that holds the necessary parameters for a thread to do a job.
///
template <class T> class ComputeParameters {
public:
  const SquareMatrix<T> *A;
  const SquareMatrix<T> *B;
  SquareMatrix<T> *C;

  /* Maybe some parameters */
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
    this->jobs.push_back(params);
    signal(waitNotEmpty);
    monitorOut();
  }

  ///
  /// \brief Requests a job to the buffer
  /// \param Reference to a ComputeParameters object which holds the necessary
  /// parameters to execute a job
  /// \return true if a job is available, false otherwise
  ///
  bool getJob(ComputeParameters<T> &parameters) { return false; }

  /* Maybe more methods */
  // TODO: Add thread task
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
  }

protected:
  int nbThreads;
  int nbBlocksPerRow;
};

#endif // THREADEDMATRIXMULTIPLIER_H
