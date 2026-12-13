const { HierarchicalNSW } = require('../lib')

describe('HierarchicalNSW', () => {
  describe('#constructor', () => {
    it('throws an error if no arguments are given', () => {
      expect(() => {
        new HierarchicalNSW()
      }).toThrow('Expected 2 arguments, but got 0.')
    })

    it('throws an error if given a non-String object to first argument', () => {
      expect(() => {
        new HierarchicalNSW(1, 3)
      }).toThrow('Invalid the first argument type, must be a string.')
    })

    it('throws an error if given a non-Number object to second argument', () => {
      expect(() => {
        new HierarchicalNSW('l2', '3')
      }).toThrow('Invalid the second argument type, must be a number.')
    })

    it('throws an error if given a String that is neither "l2", "ip", nor "cosine" to first argument', () => {
      expect(() => {
        new HierarchicalNSW('cos', 3)
      }).toThrow('Wrong space name, expected "l2", "ip", or "cosine".')
    })
  })

  describe('#initIndex', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('throws an error if no arguments are given', () => {
      expect(() => {
        index.initIndex()
      }).toThrow('Expected 1-5 arguments, but got 0.')
    })

    it('throws an error if given a non-Number argument', () => {
      expect(() => {
        index.initIndex('5')
      }).toThrow('Invalid the first argument type, must be a number.')
    })

    it('throws an error if given a non-boolean object to fifth argument', () => {
      expect(() => {
        index.initIndex(5, 16, 200, 1, 1)
      }).toThrow('Invalid the fifth argument type, must be a boolean.')
    })

    it('throws an error if empty object are given', () => {
      expect(() => {
        index.initIndex({})
      }).toThrow('Missing named argument `maxElements`, must be specified.')
    })

    it('throws an error if given a non-Number to maxElements option', () => {
      expect(() => {
        index.initIndex({ maxElements: '5' })
      }).toThrow('Invalid the named argument type `maxElements`, must be a number.')
    })
  })

  describe('#resizeIndex', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('throws an error if no arguments are given', () => {
      expect(() => {
        index.resizeIndex()
      }).toThrow('Expected 1 arguments, but got 0.')
    })

    it('throws an error if given a non-Number argument', () => {
      expect(() => {
        index.resizeIndex('0')
      }).toThrow('Invalid the first argument type, must be a number.')
    })

    it('throws an error if called before the index is initialized', () => {
      expect(() => {
        index.resizeIndex(5)
      }).toThrow('Search index has not been initialized, call `initIndex` in advance.')
    })

    it('marks the element as deleted', () => {
      index.initIndex(2)
      index.addPoint([1, 2, 3], 0)
      index.addPoint([2, 3, 4], 1)
      expect(() => {
        index.addPoint([3, 4, 5], 2)
      }).toThrow(/Hnswlib Error/)
      index.resizeIndex(3)
      index.addPoint([3, 4, 5], 2)
      expect(index.getMaxElements()).toBe(3)
    })
  })

  describe('#getIdsList', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('returns an empty array if called before the index is initialized', () => {
      expect(index.getIdsList()).toMatchObject([])
    })

    it('returns an array consists of label id', () => {
      index.initIndex(5)
      index.addPoint([1, 2, 3], 0)
      index.addPoint([2, 3, 4], 1)
      expect(index.getIdsList()).toIncludeSameMembers([1, 0])
    })
  })

  describe('#getPoint', () => {
    const index = new HierarchicalNSW('l2', 3)

    describe('when the index is not initialized', () => {
      it('returns an empty array if called before the index is initialized', () => {
        expect(index.getPoint(0)).toMatchObject([])
      })
    })

    describe('when the index has some data points', () => {
      beforeAll(() => {
        index.initIndex(3)
        index.addPoint([1, 2, 3], 0)
        index.addPoint([2, 3, 4], 1)
        index.addPoint([3, 4, 5], 2)
      })

      it('throws an error if no arguments are given', () => {
        expect(() => {
          index.getPoint()
        }).toThrow('Expected 1 arguments, but got 0.')
      })

      it('throws an error if given a non-Number argument', () => {
        expect(() => {
          index.getPoint('0')
        }).toThrow('Invalid the first argument type, must be a number.')
      })

      it('throws an error if specified a non-existent datum point', () => {
        expect(() => {
          index.getPoint(3)
        }).toThrow('Hnswlib Error: Label not found')
        index.resizeIndex(4)
        index.addPoint([4, 5, 6], 3)
        index.markDelete(3)
        expect(() => {
          index.getPoint(3)
        }).toThrow('Hnswlib Error: Label not found')
      })

      it('returns stored datum point', () => {
        expect(index.getPoint(0)).toMatchObject([1, 2, 3])
        expect(index.getPoint(1)).toMatchObject([2, 3, 4])
        expect(index.getPoint(2)).toMatchObject([3, 4, 5])
      })
    })
  })

  describe('#getMaxElements', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('returns 0 if called before the index is initialized', () => {
      expect(index.getMaxElements()).toBe(0)
    })

    it('returns maximum number of elements', () => {
      index.initIndex(10)
      expect(index.getMaxElements()).toBe(10)
    })
  })

  describe('#getCurrentCount', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('returns 0 if called before the index is initialized', () => {
      expect(index.getCurrentCount()).toBe(0)
    })

    it('returns current number of elements', () => {
      index.initIndex(5)
      index.addPoint([1, 2, 3], 0)
      index.addPoint([2, 3, 4], 1)
      expect(index.getCurrentCount()).toBe(2)
    })
  })

  describe('#getNumDimensions', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('returns number of dimensions', () => {
      expect(index.getNumDimensions()).toBe(3)
    })
  })

  describe('#getEf', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('throws an error if called before the index is initialized', () => {
      expect(() => {
        index.getEf()
      }).toThrow('Search index has not been initialized, call `initIndex` in advance.')
    })

    it('returns ef parameter value', () => {
      index.initIndex(3)
      expect(index.getEf()).toBe(10)
    })
  })

  describe('#setEf', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('throws an error if no arguments are given', () => {
      expect(() => {
        index.setEf()
      }).toThrow('Expected 1 arguments, but got 0.')
    })

    it('throws an error if given a non-Number argument', () => {
      expect(() => {
        index.setEf('0')
      }).toThrow('Invalid the first argument type, must be a number.')
    })

    it('throws an error if called before the index is initialized', () => {
      expect(() => {
        index.setEf(123)
      }).toThrow('Search index has not been initialized, call `initIndex` in advance.')
    })

    it('sets ef parameter value', () => {
      index.initIndex(3)
      index.setEf(123)
      expect(index.getEf()).toBe(123)
    })
  })

  describe('#addPoint', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('throws an error if no arguments are given', () => {
      expect(() => {
        index.addPoint()
      }).toThrow('Expected 2-3 arguments, but got 0.')
    })

    it('throws an error if given a non-Array object to first argument', () => {
      expect(() => {
        index.addPoint('[1, 2, 3]', 0)
      }).toThrow('Invalid the first argument type, must be an Array.')
    })

    it('throws an error if given a non-Number object to second argument', () => {
      expect(() => {
        index.addPoint([1, 2, 3], '0')
      }).toThrow('Invalid the second argument type, must be a number.')
    })

    it('throws an error if called before the index is initialized', () => {
      expect(() => {
        index.addPoint([1, 2, 3], 0)
      }).toThrow('Search index has not been initialized, call `initIndex` in advance.')
    })

    it('throws an error if given an array with a length different from the number of dimensions', () => {
      index.initIndex(1)
      expect(() => {
        index.addPoint([1, 2, 3, 4, 5], 0)
      }).toThrow('Invalid the given array length (expected 3, but got 5).')
    })

    it('throws an error if more element is added than the maximum number of elements.', () => {
      index.initIndex(1)
      index.addPoint([1, 2, 3], 0)
      expect(() => {
        index.addPoint([1, 2, 3], 1)
      }).toThrow(/Hnswlib Error/)
    })
  })

  describe('#addPoints', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('throws an error if no arguments are given', () => {
      expect(() => {
        index.addPoints()
      }).toThrow('Expected 2-4 arguments, but got 0.')
    })

    it('throws an error if given a non-Float32Array object to first argument', () => {
      expect(() => {
        index.addPoints([1, 2, 3], new Uint32Array([0]))
      }).toThrow('Invalid the first argument type, must be a Float32Array.')
    })

    it('throws an error if given a non-Uint32Array object to second argument', () => {
      expect(() => {
        index.addPoints(new Float32Array([1, 2, 3]), [0])
      }).toThrow('Invalid the second argument type, must be an Uint32Array.')
    })

    it('throws an error if given a non-Boolean object to third argument', () => {
      expect(() => {
        index.addPoints(new Float32Array([1, 2, 3]), new Uint32Array([0]), 'false')
      }).toThrow('Invalid the third argument type, must be a boolean.')
    })

    it('throws an error if given a non-Number object to fourth argument', () => {
      expect(() => {
        index.addPoints(new Float32Array([1, 2, 3]), new Uint32Array([0]), false, '2')
      }).toThrow('Invalid the fourth argument type, must be a number.')
    })

    it('throws an error if given a negative, fractional, or NaN number of threads', () => {
      for (const numThreads of [-1, 2.5, Number.NaN]) {
        expect(() => {
          index.addPoints(new Float32Array([1, 2, 3]), new Uint32Array([0]), false, numThreads)
        }).toThrow('Invalid the number of threads, must be a non-negative integer.')
      }
    })

    it('throws an error if called before the index is initialized', () => {
      expect(() => {
        index.addPoints(new Float32Array([1, 2, 3]), new Uint32Array([0]))
      }).toThrow('Search index has not been initialized, call `initIndex` in advance.')
    })

    it('throws an error if given an array with a length different from the number of labels times dimensions', () => {
      index.initIndex(2)
      expect(() => {
        index.addPoints(new Float32Array([1, 2, 3, 4, 5]), new Uint32Array([0, 1]))
      }).toThrow('Invalid the given array length (expected 6, but got 5).')
    })

    it('rejects if more elements are added than the maximum number of elements', async () => {
      index.initIndex(2)
      await expect(
        index.addPoints(new Float32Array([1, 2, 3, 4, 5, 6, 7, 8, 9]), new Uint32Array([0, 1, 2]), false, 1)
      ).rejects.toThrow(/Hnswlib Error/)
    })

    it('adds the datum points in parallel', async () => {
      const numPoints = 200
      const points = new Float32Array(numPoints * 3)
      for (let i = 0; i < points.length; i++) points[i] = (i * 7919) % 101
      const labels = Uint32Array.from({ length: numPoints }, (_, i) => i)
      index.initIndex(numPoints)
      expect(await index.addPoints(points, labels, false, 4)).toBeTruthy()
      expect(index.getCurrentCount()).toBe(numPoints)
      expect(index.getIdsList().sort((a, b) => a - b)).toEqual(Array.from(labels))
      for (let i = 0; i < numPoints; i += 37) {
        expect(index.getPoint(i)).toEqual(Array.from(points.subarray(i * 3, (i + 1) * 3)))
      }
    })

    it('returns the same search results as addPoint', async () => {
      const data = [
        [1, 2, 3],
        [2, 3, 4],
        [3, 4, 5],
        [4, 5, 6]
      ]
      const serial = new HierarchicalNSW('cosine', 3)
      serial.initIndex(4)
      for (const [i, point] of data.entries()) serial.addPoint(point, i)
      const batch = new HierarchicalNSW('cosine', 3)
      batch.initIndex(4)
      await batch.addPoints(new Float32Array(data.flat()), new Uint32Array([0, 1, 2, 3]))
      expect(batch.searchKnn([1, 2, 3.1], 4).neighbors).toEqual(serial.searchKnn([1, 2, 3.1], 4).neighbors)
      expect(batch.getPoint(2)).toEqual(serial.getPoint(2))
    })

    it('replaces the deleted elements if replaceDeleted is true', async () => {
      const replacing = new HierarchicalNSW('l2', 3)
      replacing.initIndex({ maxElements: 2, allowReplaceDeleted: true })
      replacing.addPoint([1, 2, 3], 0)
      replacing.addPoint([4, 5, 6], 1)
      replacing.markDelete(0)
      await replacing.addPoints(new Float32Array([7, 8, 9]), new Uint32Array([2]), true)
      expect(replacing.getIdsList().sort((a, b) => a - b)).toEqual([1, 2])
      expect(replacing.getPoint(2)).toEqual([7, 8, 9])
    })
  })

  describe('#markDelete', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('throws an error if no arguments are given', () => {
      expect(() => {
        index.markDelete()
      }).toThrow('Expected 1 arguments, but got 0.')
    })

    it('throws an error if given a non-Number argument', () => {
      expect(() => {
        index.markDelete('0')
      }).toThrow('Invalid the first argument type, must be a number.')
    })

    it('throws an error if called before the index is initialized', () => {
      expect(() => {
        index.markDelete(0)
      }).toThrow('Search index has not been initialized, call `initIndex` in advance.')
    })

    it('marks the element as deleted', () => {
      index.initIndex(2)
      index.addPoint([1, 2, 3], 0)
      index.addPoint([1, 2, 4], 1)
      index.markDelete(1)
      expect(index.searchKnn([1, 2, 4], 1).neighbors).toEqual([0])
    })
  })

  describe('#unmarkDelete', () => {
    const index = new HierarchicalNSW('l2', 3)

    it('throws an error if no arguments are given', () => {
      expect(() => {
        index.unmarkDelete()
      }).toThrow('Expected 1 arguments, but got 0.')
    })

    it('throws an error if given a non-Number argument', () => {
      expect(() => {
        index.unmarkDelete('0')
      }).toThrow('Invalid the first argument type, must be a number.')
    })

    it('throws an error if called before the index is initialized', () => {
      expect(() => {
        index.unmarkDelete(0)
      }).toThrow('Search index has not been initialized, call `initIndex` in advance.')
    })

    it('unmarks the element as deleted', () => {
      index.initIndex(2)
      index.addPoint([1, 2, 3], 0)
      index.addPoint([1, 2, 4], 1)
      index.markDelete(1)
      expect(index.searchKnn([1, 2, 4], 1).neighbors).toEqual([0])
      index.unmarkDelete(1)
      expect(index.searchKnn([1, 2, 4], 1).neighbors).toEqual([1])
    })
  })

  describe('#searchKnn', () => {
    describe('when metric space is "l2"', () => {
      const index = new HierarchicalNSW('l2', 3)

      beforeAll(() => {
        index.initIndex(3)
        index.addPoint([1, 2, 3], 0)
        index.addPoint([2, 3, 4], 1)
        index.addPoint([3, 4, 5], 2)
      })

      it('throws an error if no arguments are given', () => {
        expect(() => {
          index.searchKnn()
        }).toThrow('Expected 2-3 arguments, but got 0.')
      })

      it('throws an error if given a non-Array object to first argument', () => {
        expect(() => {
          index.searchKnn('[1, 2, 3]', 2)
        }).toThrow('Invalid the first argument type, must be an Array.')
      })

      it('throws an error if given a non-Number object to second argument', () => {
        expect(() => {
          index.searchKnn([1, 2, 3], '2')
        }).toThrow('Invalid the second argument type, must be a number.')
      })

      it('throws an error if given a non-Function to third argument', () => {
        expect(() => {
          index.searchKnn([1, 2, 3], 2, 'fnc')
        }).toThrow('Invalid the third argument type, must be a function.')
      })

      it('throws an error if given the number of neighborhoods exceeding the maximum number of elements', () => {
        expect(() => {
          index.searchKnn([1, 2, 5], 4)
        }).toThrow('Invalid the number of k-nearest neighbors (cannot be given a value greater than `maxElements`: 3).')
      })

      it('throws an error if given an array with a length different from the number of dimensions', () => {
        expect(() => {
          index.searchKnn([1, 2, 5, 4], 2)
        }).toThrow('Invalid the given array length (expected 3, but got 4).')
      })

      it('returns search results based on squared Euclidean distance', () => {
        expect(index.searchKnn([1, 2, 5], 2)).toMatchObject({ distances: [3, 4], neighbors: [1, 0] })
      })
    })

    describe('when metric space is "ip"', () => {
      const index = new HierarchicalNSW('ip', 3)

      beforeAll(() => {
        index.initIndex(3)
        index.addPoint([1, 2, 3], 0)
        index.addPoint([2, 3, 4], 1)
        index.addPoint([3, 4, 5], 2)
      })

      it('returns search results based on one minus inner product', () => {
        expect(index.searchKnn([1, 2, 5], 2)).toMatchObject({ distances: [-35, -27], neighbors: [2, 1] })
      })
    })

    describe('when metric space is "cosine"', () => {
      const index = new HierarchicalNSW('cosine', 3)

      beforeAll(() => {
        index.initIndex(3)
        index.addPoint([1, 2, 3], 0)
        index.addPoint([2, 3, 4], 1)
        index.addPoint([3, 4, 5], 2)
      })

      it('returns search results based on one minus cosine similarity', () => {
        const res = index.searchKnn([1, 2, 5], 2)
        expect(res.neighbors).toMatchObject([0, 1])
        expect(res.distances[0]).toBeCloseTo(1.0 - 20.0 / (Math.sqrt(14) * Math.sqrt(30)), 6)
        expect(res.distances[1]).toBeCloseTo(1.0 - 28.0 / (Math.sqrt(29) * Math.sqrt(30)), 6)
      })
    })

    describe('when filter function is given', () => {
      const index = new HierarchicalNSW('l2', 3)
      const filter = (label) => label % 2 === 0

      beforeAll(() => {
        index.initIndex(4)
        index.addPoint([1, 2, 3], 0)
        index.addPoint([1, 2, 5], 1)
        index.addPoint([1, 2, 4], 2)
        index.addPoint([1, 2, 5], 3)
      })

      it('returns filtered search results', () => {
        expect(index.searchKnn([1, 2, 5], 4, filter)).toMatchObject({ distances: [1, 4], neighbors: [2, 0] })
      })
    })
  })
})
