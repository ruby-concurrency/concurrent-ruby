require 'concurrent/utility/engine'

module Concurrent
  RSpec.describe Utility::EngineDetector do
    describe '#on_fluxpinel?' do
      before(:each) { stub_const('RUBY_ENGINE', 'spinel') }

      it 'returns true on the Spinel interpreter' do
        stub_const('RUBY_DESCRIPTION', 'fluxpinel 1 (spinel 39c94a4ca, ruby 4.0.10) [aarch64-darwin]')
        expect(Concurrent.on_fluxpinel?).to be true
      end

      it 'returns false in a compiled Spinel program' do
        stub_const('RUBY_DESCRIPTION', 'spinel 4.0.10 (2026.12.22) [aarch64-darwin]')
        expect(Concurrent.on_fluxpinel?).to be false
      end
    end
  end
end
