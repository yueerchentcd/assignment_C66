# Makefile for MAP55614 Assignment 6

CXX      := g++
MPI_CXX  := mpicxx

CXXFLAGS := -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -O3
THREADS  := -pthread

BOOST_ROOT ?= /home/support/rl8/spack/1.1.1/opt/spack/linux-x86_64_v3/boost-1.89.0-66rwt5vi6urjsapzm2awqxbeuwnrexld
BOOST_INC  := -isystem $(BOOST_ROOT)/include
BOOST_LIB  := -L$(BOOST_ROOT)/lib
BOOST_MPI_LIBS := -lboost_mpi-mt-d-x64 -lboost_serialization-mt-d-x64

.PHONY: all clean

all: assignment6a assignment6a_deferred assignment6b assignment6c

assignment6a: assignment6a.cc
	$(CXX) $(CXXFLAGS) $(THREADS) -o $@ $<

assignment6a_deferred: assignment6a_deferred.cc
	$(CXX) $(CXXFLAGS) $(THREADS) -o $@ $<

assignment6b: assignment6b.cc point.cc ConvexHull.cc point.h ConvexHull.h
	$(CXX) $(CXXFLAGS) $(THREADS) -o $@ assignment6b.cc point.cc ConvexHull.cc

assignment6c: assignment6c.cc
	$(MPI_CXX) $(CXXFLAGS) $(BOOST_INC) $(BOOST_LIB) -o $@ $< $(BOOST_MPI_LIBS)

clean:
	rm -f assignment6a assignment6a_deferred assignment6b assignment6c
	rm -f *.o
