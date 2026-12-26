require 'concurrent/collection/map/synchronized_map_backend'

module Concurrent
  module Collection
    RSpec.describe SynchronizedMapBackend do
      it 'computes a value' do
        map = described_class.new
        expect(map.compute(:a) { |v| (v || 0) + 1 }).to eq 1
        expect(map.compute(:a) { |v| v + 1 }).to eq 2
      end

      it 'gets and sets a value' do
        map = described_class.new
        expect(map.get_and_set(:a, 1)).to be_nil
        expect(map.get_and_set(:a, 2)).to eq 1
      end

      it 'lets the default proc use the map' do
        map = described_class.new { |h, k| h.compute_if_absent(k) { k * 2 } }
        expect(map[3]).to eq 6
        expect(map.key?(3)).to be true
      end

      it 'lets the default proc store into the map' do
        map = described_class.new { |h, k| h[k] = h.size }
        expect([map[:a], map[:b], map[:a]]).to eq [0, 1, 0]
      end

      it 'is safe across threads' do
        map = described_class.new
        threads = Array.new(8) do |i|
          Thread.new { 500.times { |j| map.compute(:n) { |v| (v || 0) + 1 }; map[[i, j]] = j } }
        end
        threads.each(&:join)
        expect(map[:n]).to eq 4000
        expect(map.size).to eq 4001
      end
    end
  end
end
